"""Exercise traceability validation without changing registered SIM cases."""

import re
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / 'scripts'))
from test_flow_catalog import load_flows, parse_block, registered_id, source_symbol


class TestFlowMetadata(unittest.TestCase):
    def test_distinguishes_registered_parameterized_instances(self):
        rows = {'Suite.Values': {'macro': 'TEST_P'}, 'Suite.Plain': {'macro': 'TEST'}}
        self.assertEqual(registered_id('Inputs/Suite.Values/NamedInput', rows), 'Suite.Values')
        self.assertEqual(registered_id('Suite.Values/0', rows), 'Suite.Values')
        self.assertEqual(registered_id('Suite.Plain/0', rows), 'Suite.Plain/0')

    def test_rejects_mismatched_id(self):
        flow = load_flows()['TargetTopologyIntegration.T1ConfirmedNotAppliedDoesNotCreateBinding']
        path = Path(__file__).resolve().parents[3] / flow['test_source']
        text = path.read_text()
        block = re.search(r'^// id: ' + re.escape(flow['test_id']) +
                          r'$.*?^// SIM_TEST_FLOW_END$', text, re.MULTILINE | re.DOTALL)
        fields = block[0].removesuffix('// SIM_TEST_FLOW_END').rstrip()
        with self.assertRaisesRegex(ValueError, 'must match GoogleTest declaration'):
            parse_block(fields, 'TargetTopologyIntegration', 'UnregisteredName',
                        'TEST', flow['test_source'], flow['test_line'])

    def test_rejects_a_test_path_as_production_source(self):
        with self.assertRaisesRegex(ValueError, 'invalid production source'):
            source_symbol('test/cases/target/account/discovery/topology_service_test.cpp',
                          'SimTopologyService::DiscoverAccount')
