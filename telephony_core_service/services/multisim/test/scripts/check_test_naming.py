#!/usr/bin/env python3
"""Check the names of Target test-only types, preserving registered suite aliases."""

import re
import sys

from _paths import TEST

TYPE = re.compile(
    r'^(?P<indent>[ \t]*)(?:class|struct)\s+(?P<name>\w+)(?:\s+final)?'
    r'\s*(?::(?!:)(?P<bases>[^{};]+))?\s*\{', re.MULTILINE)
NAMED_DOUBLE = re.compile(r'^(?:Fake|Mock|Stub|Spy|Recording|FaultInjecting)[A-Z]\w*$')
HELPER = re.compile(r'^\w+Test(?:Fixture|Driver|Scenario|DataBuilder|Ports|Timeline|Record)$')


def check():
    errors = []
    directory = TEST / 'cases/target'
    for path in sorted(directory.rglob('*')):
        if path.suffix not in ('.cpp', '.h'):
            continue
        source = path.read_text()
        relative = path.relative_to(TEST)
        types = list(TYPE.finditer(source))
        if types and 'namespace OHOS::Telephony::MultiSim::Test {' not in source:
            errors.append(f'{relative}: missing Target test namespace')
        for declaration in types:
            name = declaration['name']
            bases = declaration['bases'] or ''
            if 'testing::Test' in bases:
                valid = name.endswith('TestFixture')
            elif bases:
                valid = bool(NAMED_DOUBLE.fullmatch(name)) or name.endswith('TestFixture')
            elif declaration['indent']:
                # Nested value records take their context from the enclosing type.
                continue
            else:
                valid = bool(HELPER.fullmatch(name) or NAMED_DOUBLE.fullmatch(name))
            if not valid:
                line = source.count('\n', 0, declaration.start()) + 1
                errors.append(f'{relative}:{line}: test type {name} needs a role-specific name')
    if errors:
        raise ValueError('\n'.join(errors))
    print('Target test naming: PASS')


if __name__ == '__main__':
    try:
        check()
    except ValueError as error:
        sys.exit(str(error))
