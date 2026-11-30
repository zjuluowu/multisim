"""Enforce reviewed repairs as passes while retaining immutable historical signatures."""
import hashlib,json,re
from pathlib import Path
from _paths import TEST

PRIMARY_EVIDENCE_PROFILES = {
    'legacy_sim_records': {
        'properties': {
            'business_assertions_before_cleanup': 'PASS',
            'strict_ril_expectations_verified': 'PASS',
            'object_lifetime': 'PASS',
            'component_object_lifetime': 'PASS',
            'initialization_ready_idle': 'PASS',
            'external_boundary_scope': 'strict_get_imsi',
            'initialization_scope': 'sim_state_manager',
        },
        'positive_counts': ('get_imsi_call_count',),
    },
    'legacy_provider_reload': {
        'properties': {
            'business_assertions_before_cleanup': 'PASS',
            'strict_ril_expectations_verified': 'PASS',
            'object_lifetime': 'PASS',
            'component_object_lifetime': 'PASS',
            'provider_expectations_verified': 'PASS',
            'initialization_ready_idle': 'PASS',
            'external_boundary_scope': 'provider_queries_no_ril',
            'initialization_scope': 'multi_sim_controller_database',
        },
        'positive_counts': ('provider_query_count',),
    },
}

PRIMARY_EVIDENCE_CLASSIFICATIONS = {
    'RealSimPrimary.ImsiRecordsValueContract': 'legacy_sim_records',
    'RealSimPrimary.FreshAccountReloadKeepsViewsIndependent': 'legacy_provider_reload',
    'RealSimPrimary.SparseAccountReloadPreservesLegacyObservation': 'legacy_provider_reload',
    'RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind': 'legacy_provider_reload',
}


def primary_evidence_reasons(name, props):
    profile = props.get('primary_evidence_profile')
    classified = PRIMARY_EVIDENCE_CLASSIFICATIONS.get(name)
    if profile is None:
        if classified is not None:
            return ['primary_evidence_profile_missing:' + name + ':' + classified]
        required = ['business_assertions_before_cleanup', 'strict_ril_expectations_verified',
                    'object_lifetime', 'initialization_ready_idle']
        return [] if all(props.get(key) == 'PASS' for key in required) else [
            'primary_evidence_missing:' + name]
    if not name.startswith('RealSimPrimary.'):
        return ['primary_evidence_profile_outside_scope:' + name]
    if props.get('primary_evidence_test_id') != name:
        return ['primary_evidence_identity_mismatch:' + name]
    policy = PRIMARY_EVIDENCE_PROFILES.get(profile)
    if policy is None:
        return ['primary_evidence_profile_unknown:' + name]
    if classified != profile:
        return ['primary_evidence_profile_binding_mismatch:' + name]
    reasons = []
    for key, expected in policy['properties'].items():
        if props.get(key) != expected:
            reasons.append('primary_evidence_profile_missing:' + name + ':' + profile + ':' + key)
    for key in policy['positive_counts']:
        try:
            positive = int(props.get(key, '0')) > 0
        except (TypeError, ValueError):
            positive = False
        if not positive:
            reasons.append('primary_evidence_profile_missing:' + name + ':' + profile + ':' + key)
    return reasons


def signature(text):
    return re.sub(r'^[^\n]*\.(?:h|hpp|cpp|cc):\d+\n','',text,flags=re.M).strip()

def load_known():
    # Historical signatures extracted from immutable original XML; resolved
    # entries are required to pass by the separate active repair policy. Runtime
    # classification must not open a historical runner or evidence archive.
    data=(TEST/'cases/data/known_failures.json').read_bytes()
    if hashlib.sha256(data).hexdigest()!='baeb7f854a119e67d2846f886839cf6b7af78ae8d808e4e92bf3d4d66c54423d':
        raise RuntimeError('Known-failure policy differs from the reviewed original five signatures')
    actual=json.loads(data)['known_failures']
    if len(actual)!=5:raise RuntimeError('Expected exactly five known signatures')
    return actual

def load_resolved():
    path = TEST/'cases/data/resolved_failures.json'
    if not path.is_file():
        raise RuntimeError('Resolved repair policy missing; historical failure acceptance cannot be restored')
    names = json.loads(path.read_text())['resolved']
    if (not isinstance(names, list) or not all(isinstance(name, str) for name in names) or
            len(names) != len(set(names)) or set(names) != set(load_known())):
        raise RuntimeError('Resolved policy must retain all five reviewed repairs exactly once')
    return set(names)

def evaluate(rows,commands,resolved=None):
    known=load_known()
    resolved=load_resolved() if resolved is None else set(resolved)
    reasons=[];observed=[]
    names=[r['id'] for r in rows]
    if len(names)!=len(set(names)):reasons.append('duplicate_cases')
    for name in sorted(set(PRIMARY_EVIDENCE_CLASSIFICATIONS)-set(names)):
        reasons.append('primary_evidence_case_missing:'+name)
    coverage=TEST/'docs/Full_Replacement_Coverage.json'
    if not coverage.is_file():reasons.append('coverage_manifest_missing')
    else:
        required={r['new_id'] for r in json.loads(coverage.read_text())['cases']}
        for name in sorted(required-set(names)):reasons.append('missing_case:'+name)
    for row in rows:
        name=row['id'];status=row['status']
        if not row.get('valid_xml'):reasons.append('invalid_xml:'+name)
        if row.get('unsafe_runtime'):reasons.append('unsafe_runtime:'+name)
        props=row.get('details',{}).get('properties',{})
        if props.get('primary_evidence_profile') is not None and not name.startswith('RealSimPrimary.'):
            reasons.extend(primary_evidence_reasons(name, props))
        elif status=='PASS' and name.startswith('RealSimPrimary.') and 'InitializesReal' not in name:
            reasons.extend(primary_evidence_reasons(name, props))
        if name in resolved:
            if status != "PASS" or row.get("exit_code") != 0 or row.get("details",{}).get("failures"):
                reasons.append("resolved_defect_regressed:"+name)
        elif name in known:
            failures=[signature(f) for f in row.get('details',{}).get('failures',[])]
            # Classifier stores message and body; both must match their fixed pair.
            if status!='FAIL' or row.get('exit_code')!=1 or failures!=known[name]['classifier_failures']:
                reasons.append('known_signature_changed:'+name)
            else:observed.append(name)
        elif status!='PASS':reasons.append('new_or_unaccepted_failure:'+name)
    for command in commands:
        if command['status']!='PASS' and not (command['name'] in {r.get('target') for r in rows}):
            reasons.append('command_'+command['status'].lower()+':'+command['name'])
    return {'status':'FAIL' if reasons else 'PASS','raw_test_status':'FAIL' if any(r['status']=='FAIL' for r in rows) else 'PASS',
            'known_failures':observed,'reasons':reasons,'passed':sum(r['status']=='PASS' for r in rows),'failed':sum(r['status']=='FAIL' for r in rows)}
