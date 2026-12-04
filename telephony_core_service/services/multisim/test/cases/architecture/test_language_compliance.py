#!/usr/bin/env python3
"""Negative controls for the Target Host C++ language admission gate."""

import sys as _sys
from pathlib import Path as _Path
_TEST_ROOT = next(p for p in _Path(__file__).resolve().parents if (p / 'scripts/_paths.py').is_file())
_sys.path.insert(0, str(_TEST_ROOT / 'scripts'))
from _paths import TEST as _TEST
_sys.path.insert(0, str(_TEST / 'cases/architecture'))

import json
from pathlib import Path
import tempfile
import unittest

from check_language_compliance import check_language_compliance, inspect_source
from host_build_contract import check_target_compile_flags


class LanguageCompliance(unittest.TestCase):
    def test_forbidden_target_syntax(self):
        for fragment in ('void f() { throw 1; }', 'void f() { try {} catch (...) {} }',
                         'void f() { auto x = dynamic_cast<A *>(value); }',
                         'void f() { auto x = typeid(value); }',
                         'void f() { std::rethrow_exception(value); }'):
            with self.subTest(fragment=fragment):
                with self.assertRaises(ValueError):
                    inspect_source('production.cpp', fragment)

    def test_comments_and_strings_are_not_syntax(self):
        inspect_source('production.cpp', 'const char *message = "throw typeid"; // catch dynamic_cast\n'
                                            '/* try { throw 1; } */\n')

    def test_test_only_language_syntax_is_out_of_scope(self):
        with tempfile.TemporaryDirectory(prefix='multisim-test-language-') as temporary:
            source = Path(temporary)
            test = source / 'test' / 'fixture.cpp'
            test.parent.mkdir()
            test.write_text('void fixture() { throw 1; }\n')
            self.assertEqual(check_language_compliance(source)['files'], 0)

    def compile_database(self, command, include=True):
        self.temporary = tempfile.TemporaryDirectory(prefix='multisim-language-flags-')
        self.addCleanup(self.temporary.cleanup)
        root = Path(self.temporary.name)
        production = root / 'services/multisim'
        production.mkdir(parents=True)
        source = production / 'account/target.cpp'
        source.parent.mkdir()
        source.write_text('int target;')
        row = {'directory': str(root), 'file': str(source), 'command': command}
        database = root / 'compile_commands.json'
        database.write_text(json.dumps([row] if include else []))
        return database, production

    def test_compile_flags_require_final_disable(self):
        database, production = self.compile_database(
            'clang++ -fno-exceptions -fno-rtti -c account/target.cpp')
        result = check_target_compile_flags(database, production, {'account/target.cpp'})
        self.assertEqual(result['compile_units'], 1)

    def test_missing_or_reenabled_compile_flags_fail(self):
        for command in (
            'clang++ -fno-rtti -c account/target.cpp',
            'clang++ -fno-exceptions -fno-rtti -frtti -c account/target.cpp',
            'clang++ -fno-exceptions -fexceptions -fno-rtti -c account/target.cpp',
        ):
            with self.subTest(command=command):
                database, production = self.compile_database(command)
                with self.assertRaises(ValueError):
                    check_target_compile_flags(database, production, {'account/target.cpp'})

    def test_missing_compile_coverage_fails(self):
        database, production = self.compile_database('', include=False)
        with self.assertRaises(ValueError):
            check_target_compile_flags(database, production, {'account/target.cpp'})

    def test_test_sources_are_not_scanned_as_target_production(self):
        database, production = self.compile_database('clang++ -fexceptions -frtti -c test/case.cpp')
        row = json.loads(database.read_text())[0]
        test = production / 'test/case.cpp'
        test.parent.mkdir()
        test.write_text('void f() { throw 1; }')
        row['file'] = str(test)
        database.write_text(json.dumps([row]))
        result = check_target_compile_flags(database, production, set())
        self.assertEqual((result['production_sources'], result['test_sources']), (0, 1))


if __name__ == '__main__':
    unittest.main()
