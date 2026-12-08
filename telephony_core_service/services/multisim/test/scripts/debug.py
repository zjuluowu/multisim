#!/usr/bin/env python3
"""Run one GoogleTest under LLDB and retain first-stop and exit evidence."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shlex
import subprocess
import tempfile
from time import perf_counter
import xml.etree.ElementTree as ET
from run_gtest import classify as classify_gtest, discover, host_environment, parse_listing



def mapped_debug(args, binary, case, session, env, discovery_seconds):
    script = Path(__file__).with_name('flow_lldb.py')
    evidence = session / 'breakpoints.jsonl'
    mapping = [case, '--evidence', str(evidence)]
    if not args.interactive:
        mapping.append('--batch')
    for symbol in args.boundary_breakpoint:
        mapping += ['--boundary', symbol]
    command = ['lldb']
    if not args.interactive:
        command.append('--batch')
    command += [
        '-O', 'settings set symbols.enable-external-lookup false',
        '-o', 'settings set target.disable-aslr false',
        '-o', 'command script import ' + shlex.quote(str(script)),
        '-o', 'sim-flow-breakpoints ' + shlex.join(mapping),
        '-o', 'run', '--', str(binary), '--gtest_filter=' + case,
        '--gtest_output=xml:' + str(session / 'case.xml'),
    ]
    started = perf_counter()
    code = None
    process_text = ''
    launch_error = None
    try:
        if args.interactive:
            code = subprocess.run(command, env=env, cwd=session).returncode
        else:
            with (session / 'lldb.log').open('w') as log:
                code = subprocess.run(command, env=env, cwd=session, stdout=log,
                                      stderr=subprocess.STDOUT, timeout=120).returncode
    except (OSError, subprocess.TimeoutExpired) as error:
        launch_error = str(error)
    if not args.interactive:
        process_text = (session / 'lldb.log').read_text()
    exits = re.findall(r'exited with status = (-?\d+)', process_text)
    inferior_exit = int(exits[-1]) if exits else None
    # Interactive LLDB owns the terminal. Its exit code does not represent the inferior.
    xml = session / 'case.xml'
    test_status, test_reason = classify_gtest(xml, case, inferior_exit or 0)
    if (not args.interactive and inferior_exit is None and test_status == 'PASS'):
        test_status, test_reason = 'FAIL', 'Missing inferior exit status'
    events = [json.loads(line) for line in evidence.read_text().splitlines()] if evidence.exists() else []
    hits = {event['symbol']: event for event in events if event['event'] == 'hit'}
    locations = [event for event in events if event['event'] == 'resolution']
    for item in locations:
        if item['symbol'] in hits:
            item['hit'] = hits[item['symbol']]
        elif item['status'] == 'RESOLVED':
            completed = inferior_exit is not None or (args.interactive and xml.exists())
            item['status'] = 'RESOLVED_NOT_EXECUTED' if completed else 'RUN_INCOMPLETE'
    production = [item for item in locations if item['kind'] == 'production']
    passed = bool(production) and all(
        'hit' in item and (not item.get('module') or
                           Path(item['hit']['actual_module']).resolve() == binary.with_name(item['module']))
        for item in production
    ) and test_status == 'PASS' and code == 0
    report = {
        'status': 'PASS' if passed else 'FAIL', 'scope': 'Target production debugger verification',
        'test_id': case, 'binary': str(binary), 'binary_sha256': hashlib.sha256(binary.read_bytes()).hexdigest(),
        'command': command, 'debugger_exit_code': code, 'inferior_exit_code': inferior_exit,
        'test_result': test_status, 'test_reason': test_reason, 'launch_error': launch_error,
        'breakpoints': locations, 'interactive': args.interactive,
        'timings': {'discovery_seconds': discovery_seconds, 'lldb_seconds': perf_counter() - started},
    }
    (session / 'result.json').write_text(json.dumps(report, indent=2) + '\n')
    print(f'{case}: {report["status"]} ({test_status}); evidence: {session}', flush=True)
    for item in locations:
        print(f'{item["symbol"]}: {"HIT" if "hit" in item else item["status"]}', flush=True)
    return int(not passed)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, required=True)
    parser.add_argument('--filter', required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--breakpoint', default='OHOS::Telephony::SimStateManager::UnlockPin')
    parser.add_argument('--discovery-file', type=Path, help=argparse.SUPPRESS)
    parser.add_argument('--env', action='append', default=[])
    parser.add_argument('--slot', type=int)
    parser.add_argument('--flow', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('--interactive', action='store_true')
    parser.add_argument('--boundary-breakpoint', action='append', default=[])
    parser.add_argument('--primary-cleanup-diagnostic', action='store_true')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    session = Path(tempfile.mkdtemp(prefix='debug-', dir=args.output.resolve()))
    binary = args.binary.resolve()
    overrides = (dict(SIM_HOST_BOOT_SLOT_COUNT='2', SIM028_INIT_MODEL='single-active')
                 if binary.name in ('sim_primary_slot_real_test', 'sim_bootstrap_characterization') else {})
    overrides.update(dict(value.split('=', 1) for value in args.env))
    if 'LLVM_PROFILE_FILE' in overrides:
        parser.error('profile isolation cannot be overridden')
    env = host_environment(binary, session/'coverage-%p.profraw', overrides)
    started = perf_counter()
    if args.discovery_file:
        cases = parse_listing(args.discovery_file.read_text())
    else:
        cases, _ = discover(binary, args.filter, env, 60)
    discovery_seconds = perf_counter() - started
    if len(cases) != 1:
        raise SystemExit('Debug requires one selected case')
    if args.flow:
        return mapped_debug(args, binary, cases[0], session, env, discovery_seconds)
    slot_required = args.slot is not None or any(
        name in args.breakpoint for name in ('SimStateManager', 'CoreServiceSim'))
    command = ['lldb', '--batch', '-O', 'settings set symbols.enable-external-lookup false',
               '-o', 'settings set target.disable-aslr false',
               '-o', 'breakpoint set -n '+args.breakpoint, '-o', 'run', '-o', 'thread backtrace']
    if slot_required:
        command += ['-o', 'frame variable slotId']
    command += ['-o', 'breakpoint disable 1', '-o', 'continue', '--', str(binary),
                '--gtest_filter='+cases[0], '--gtest_output=xml:'+str(session/'case.xml')]
    first_stop = None
    started = perf_counter()
    with (session/'lldb.log').open('w') as log, subprocess.Popen(
            command, env=env, cwd=session, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as debugger:
        for line in debugger.stdout:
            if first_stop is None and re.search(r'stop reason = breakpoint 1(?:\.|\b)', line):
                first_stop = perf_counter() - started
            log.write(line)
        code = debugger.wait()
    elapsed = perf_counter() - started
    started = perf_counter()
    text = (session/'lldb.log').read_text()
    expected = 1 if args.primary_cleanup_diagnostic else 0
    slots = [int(value) for value in re.findall(r'\bslotId = (-?\d+)', text)]
    symbol_hit = args.breakpoint.rsplit('::', 1)[-1] in text
    passed = (code == 0 and first_stop is not None and symbol_hit
              and (not slot_required or bool(slots)) and (args.slot is None or args.slot in slots)
              and '1 test from 1 test suite ran.' in text and f'exited with status = {expected}' in text)
    classification = None
    if args.primary_cleanup_diagnostic:
        from primary_results import classify
        xml = session/'case.xml'
        rows = list(ET.parse(xml).getroot().iter('testcase')) if xml.is_file() else []
        if len(rows) == 1:
            classification = classify(rows[0], 1, text)
        passed = passed and classification is not None and classification['classification'] == 'cleanup_only'
    result = {'status': 'PASS' if passed else 'FAIL', 'scope': 'debugger verification',
              'command': command, 'debugger_exit_code': code, 'expected_sut_exit_code': expected,
              'primary_result': classification, 'observed_slots': slots, 'profile': env['LLVM_PROFILE_FILE'],
              'binary_sha256': hashlib.sha256(binary.read_bytes()).hexdigest(), 'platform': platform.platform(),
              'timings': {'discovery_seconds': discovery_seconds, 'discovery_processes': int(not args.discovery_file),
                          'lldb_seconds': elapsed, 'first_breakpoint_seconds': first_stop,
                          'classification_and_provenance_seconds': perf_counter() - started}}
    (session/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    print(session)
    return int(not passed)


if __name__ == '__main__':
    raise SystemExit(main())
