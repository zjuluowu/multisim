#!/usr/bin/env python3
"""Reject explicit exceptions and RTTI in MultiSIM Target production syntax."""

import re
from pathlib import Path

FORBIDDEN = {
    'exception syntax': re.compile(r'\b(?:try|catch|throw)\b'),
    'exception API': re.compile(
        r'\bstd::(?:exception_ptr|current_exception|rethrow_exception|make_exception_ptr|rethrow_nested)\b'),
    'RTTI': re.compile(
        r'\bdynamic_cast\b|\btypeid\b|\bstd::type_info\b|\bstd::type_index\b|\bdynamic_pointer_cast\b'),
}


def source_code(text):
    return re.sub(
        r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*[\s\S]*?\*/',
        lambda match: ' ' if match[0].startswith(('"', "'", '//', '/*')) else match[0],
        re.sub(r'\\\r?\n', '', text))


def inspect_source(path, text):
    code = source_code(text)
    for category, pattern in FORBIDDEN.items():
        match = pattern.search(code)
        if match:
            raise ValueError(f'{path}: forbidden {category}: {match.group(0)}')


def check_language_compliance(source):
    files = 0
    for path in sorted(source.rglob('*')):
        if not path.is_file() or path.suffix not in {'.h', '.hpp', '.cpp', '.cc', '.cxx'}:
            continue
        relative = path.relative_to(source)
        if relative.parts[0] in {'test', 'tools'}:
            continue
        inspect_source(relative.as_posix(), path.read_text())
        files += 1
    return {'files': files, 'forbidden_categories': sorted(FORBIDDEN)}
