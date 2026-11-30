import copy,json,sys,unittest
from pathlib import Path
T=next(p for p in Path(__file__).resolve().parents if (p/"scripts/_paths.py").is_file());sys.path.insert(0,str(T/'scripts'))
from ci_gate import evaluate as current_evaluate
def evaluate(rows,commands):
 return current_evaluate(rows,commands,resolved=set())
class Gate(unittest.TestCase):
 def profile_row(self, name='RealSimPrimary.ImsiRecordsValueContract'):
  row=next(r for r in self.rows if r['id']==name)
  profile='legacy_sim_records' if name.endswith('.ImsiRecordsValueContract') else 'legacy_provider_reload'
  props=row['details']['properties']
  props.update({
   'primary_evidence_profile':profile,
   'primary_evidence_test_id':name,
   'component_object_lifetime':'PASS',
   'external_boundary_scope':'strict_get_imsi' if profile=='legacy_sim_records' else 'provider_queries_no_ril',
   'initialization_scope':'sim_state_manager' if profile=='legacy_sim_records' else 'multi_sim_controller_database',
  })
  if profile=='legacy_sim_records':
   props['get_imsi_call_count']='3'
  else:
   props.update({'provider_expectations_verified':'PASS','provider_query_count':'4'})
  return row

 def setUp(self):
  known=json.loads((T/'cases/data/known_failures.json').read_text())['known_failures'];self.rows=[]
  for r in json.loads((T/'docs/Full_Replacement_Coverage.json').read_text())['cases']:
   name=r['new_id'];self.rows.append({'id':name,'status':'FAIL' if name in known else 'PASS','exit_code':1 if name in known else 0,'valid_xml':True,'details':{'failures':copy.deepcopy(known[name]['classifier_failures']) if name in known else [],'properties':dict.fromkeys(['business_assertions_before_cleanup','strict_ril_expectations_verified','object_lifetime','initialization_ready_idle'],'PASS')}})
  for name in ['RealSimPrimary.ImsiRecordsValueContract',
               'RealSimPrimary.FreshAccountReloadKeepsViewsIndependent',
               'RealSimPrimary.SparseAccountReloadPreservesLegacyObservation',
               'RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind']:
   self.rows.append({'id':name,'status':'PASS','exit_code':0,'valid_xml':True,
                     'details':{'failures':[],'properties':dict.fromkeys(
                         ['business_assertions_before_cleanup','strict_ril_expectations_verified',
                          'object_lifetime','initialization_ready_idle'],'PASS')}})
   self.profile_row(name)
 def test_known_failures_remain_raw_failures(self):
  r=evaluate(self.rows,[]);self.assertEqual(r['status'],'PASS');self.assertEqual(r['raw_test_status'],'FAIL');self.assertEqual(r['failed'],5)
 def test_new_failure_rejected(self):
  self.rows.append({'id':'New.Regression','status':'FAIL','exit_code':1,'valid_xml':True});self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_sanitizer_does_not_match_known_failure(self):
  row=next(r for r in self.rows if r['status']=='FAIL');row['unsafe_runtime']=True;self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_missing_case_rejected(self):
  self.rows.pop();self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_missing_xml_rejected(self):
  self.rows[0]['valid_xml']=False;self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_extra_assertion_is_not_known(self):
  row=next(r for r in self.rows if r['status']=='FAIL');row['details']['failures'].append('new assertion');self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_skip_is_not_pass(self):
  self.rows[0]['status']='UNSUPPORTED';self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_block_is_not_pass(self):
  self.rows[0]['status']='BLOCKED';self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_cleanup_cannot_be_hidden_in_business_pass(self):
  row=next(r for r in self.rows if '.C0Core' in r['id']);row['details']['properties']['object_lifetime']='FAIL';self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_duplicate_cases_rejected(self):
  self.rows.append(self.rows[0]);self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_reviewed_fix_requires_pass(self):
  row=next(r for r in self.rows if r['status']=='FAIL');name=row['id']
  self.assertEqual(current_evaluate(self.rows,[],resolved={name})['status'],'FAIL')
  row['status']='PASS';row['exit_code']=0;row['details']['failures']=[]
  self.assertEqual(current_evaluate(self.rows,[],resolved={name})['status'],'PASS')
 def test_unreviewed_pass_does_not_erase_known_failure(self):
  row=next(r for r in self.rows if r['status']=='FAIL');row['status']='PASS';row['exit_code']=0
  self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_reviewed_component_profiles_are_admission_evidence(self):
  names=['RealSimPrimary.ImsiRecordsValueContract',
         'RealSimPrimary.FreshAccountReloadKeepsViewsIndependent',
         'RealSimPrimary.SparseAccountReloadPreservesLegacyObservation',
         'RealSimPrimary.SparseAccountsKeepTheirIdentityAfterProviderSlotRebind']
  for name in names:self.profile_row(name)
  self.assertEqual(evaluate(self.rows,[])['status'],'PASS')
 def test_profile_missing_business_evidence_fails(self):
  row=self.profile_row();row['details']['properties']['business_assertions_before_cleanup']='NOT_RUN'
  self.assertIn('primary_evidence_profile_missing:', '\n'.join(evaluate(self.rows,[])['reasons']))
 def test_classified_test_without_profile_fails(self):
  row=next(r for r in self.rows if r['id']=='RealSimPrimary.ImsiRecordsValueContract')
  for key in ('primary_evidence_profile','primary_evidence_test_id','component_object_lifetime',
              'external_boundary_scope','initialization_scope','get_imsi_call_count'):
   row['details']['properties'].pop(key,None)
  self.assertIn('primary_evidence_profile_missing:'+row['id']+':legacy_sim_records',
                evaluate(self.rows,[])['reasons'])
 def test_profile_missing_external_boundary_evidence_fails(self):
  row=self.profile_row('RealSimPrimary.FreshAccountReloadKeepsViewsIndependent')
  del row['details']['properties']['provider_expectations_verified']
  self.assertIn('provider_expectations_verified', '\n'.join(evaluate(self.rows,[])['reasons']))
 def test_profile_component_lifetime_failure_fails(self):
  row=self.profile_row();row['details']['properties']['component_object_lifetime']='FAIL'
  self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_profile_initialization_not_run_fails(self):
  row=self.profile_row();row['details']['properties']['initialization_ready_idle']='NOT_RUN'
  self.assertEqual(evaluate(self.rows,[])['status'],'FAIL')
 def test_profile_execution_failure_skip_and_invalid_xml_fail(self):
  row=self.profile_row()
  for field,value in [('status','FAIL'),('status','UNSUPPORTED'),('valid_xml',False)]:
   with self.subTest(field=field,value=value):
    replacement=copy.deepcopy(self.rows);candidate=next(r for r in replacement if r['id']==row['id'])
    candidate[field]=value
    if field=='status':candidate['exit_code']=1 if value=='FAIL' else 2
    self.assertEqual(evaluate(replacement,[])['status'],'FAIL')
 def test_profile_identity_must_match_test_id(self):
  row=self.profile_row();row['details']['properties']['primary_evidence_test_id']='RealSimPrimary.OtherTest'
  self.assertIn('primary_evidence_identity_mismatch:'+row['id'],evaluate(self.rows,[])['reasons'])
 def test_profile_rename_cannot_bypass_required_coverage(self):
  row=self.profile_row();original=row['id'];row['id']='RealSimPrimary.ImsiRecordsValueContractRenamed'
  reasons=evaluate(self.rows,[])['reasons']
  self.assertIn('primary_evidence_case_missing:'+original,reasons)
  self.assertIn('primary_evidence_identity_mismatch:'+row['id'],reasons)
 def test_profile_unknown_scope_fails_closed(self):
  row=self.profile_row();row['details']['properties']['primary_evidence_profile']='legacy_unreviewed'
  self.assertIn('primary_evidence_profile_unknown:'+row['id'],evaluate(self.rows,[])['reasons'])
if __name__=='__main__':unittest.main()
