#!/usr/bin/env python3
"""Enforce the MultiSIM Target C++ identifier boundary."""

import re
import sys
from pathlib import Path

from _paths import TEST, REPO


ROOT = TEST.parent
PRODUCTION_DIRECTORIES = ("account", "role_assignment", "card", "device", "infrastructure")
TYPE_EXTERNAL_EXCEPTIONS = {
    "card/runtime/card_runtime.h": {
        "EsimManager": "OpenHarmony Legacy eSIM manager forward declaration.",
        "IccDiallingNumbersManager": "OpenHarmony Legacy SIM number manager forward declaration.",
        "ITelRilManager": "OpenHarmony RIL manager interface.",
        "RadioProtocolController": "Legacy Radio protocol controller forward declaration.",
        "StkManager": "Legacy STK manager forward declaration.",
    },
    "infrastructure/compatibility/api/real_sim_count_query.h": {
        "RealSimCountHostPort": "Guarded alias for the immutable G2a Host reference.",
        "RealSimCountQuery": "Guarded alias for the immutable G2a Host reference.",
    },
}
FORBIDDEN_STAGE_CODES = re.compile(r"\b[A-Za-z_]\w*(?:C0|C1|G1|M1)\w*\b")
TYPE_DECLARATION = re.compile(r"^(class|struct|enum\s+class|enum)\s+([A-Za-z_]\w*)")
TYPE_ALIAS = re.compile(r"^using\s+([A-Za-z_]\w*)\s*=")
MEMBER_DECLARATION = re.compile(
    r"^\s*(?:const\s+|mutable\s+)?[A-Za-z_:]\S*(?:\s*<[^;{}()]+>)?"
    r"(?:\s*[*&])?\s+([A-Za-z_]\w*)\s*(?:\{[^;]*\}|\s*=[^;]*)?\s*;"
)


def production_files():
    for directory in PRODUCTION_DIRECTORIES:
        for path in (ROOT / directory).rglob("*"):
            if path.suffix in (".h", ".cpp"):
                yield path


def source_without_comments(text):
    result = []
    block_comment = False
    for line in text.splitlines():
        visible = []
        index = 0
        while index < len(line):
            if block_comment:
                end = line.find("*/", index)
                if end < 0:
                    index = len(line)
                    continue
                block_comment = False
                index = end + 2
            elif line.startswith("//", index):
                index = len(line)
            elif line.startswith("/*", index):
                block_comment = True
                index += 2
            else:
                visible.append(line[index])
                index += 1
        result.append("".join(visible))
    return "\n".join(result)


def relative(path):
    return path.relative_to(ROOT).as_posix()


def check_types(path, lines, errors):
    exceptions = TYPE_EXTERNAL_EXCEPTIONS.get(relative(path), {})
    for line_number, line in enumerate(lines, 1):
        match = TYPE_DECLARATION.match(line)
        alias = TYPE_ALIAS.match(line)
        name = (match.group(2) if match else alias.group(1) if alias else None)
        if name and not name.startswith("Sim") and name not in exceptions:
            errors.append(f"{relative(path)}:{line_number}: top-level type {name} lacks Sim prefix")


def check_members(path, text, errors):
    depth = 0
    parentheses = 0
    records = []
    lines = text.splitlines()
    for line_number, line in enumerate(lines, 1):
        opening_depth = depth
        declaration = re.match(r"^\s*(?:class|struct)\s+[A-Za-z_]\w*[^;{]*\{", line)
        inline_record = re.search(r"\b(?:class|struct)\s+[A-Za-z_]\w*[^{;]*\{(.*)\}", line)
        if inline_record and re.match(r"^\s*(?:class|struct)\s+", line):
            for fragment in inline_record.group(1).split(";"):
                field = MEMBER_DECLARATION.match(fragment.strip() + ";")
                if field and "(" not in fragment and not field.group(1).startswith("sim"):
                    errors.append(
                        f"{relative(path)}:{line_number}: member {field.group(1)} lacks sim prefix")
        if records and depth == records[-1] and parentheses == 0:
            field = MEMBER_DECLARATION.match(line)
            if field and not line.lstrip().startswith("using "):
                name = field.group(1)
                if "(" not in line and not name.startswith("sim"):
                    errors.append(f"{relative(path)}:{line_number}: member {name} lacks sim prefix")
        if declaration and "enum class" not in line:
            records.append(opening_depth + 1)
        depth += line.count("{") - line.count("}")
        parentheses += line.count("(") - line.count(")")
        while records and depth < records[-1]:
            records.pop()


def check_identifiers(path, text, errors):
    for line_number, line in enumerate(text.splitlines(), 1):
        for match in FORBIDDEN_STAGE_CODES.finditer(line):
            errors.append(
                f"{relative(path)}:{line_number}: production identifier {match.group(0)} "
                "contains an internal stage code"
            )
        for match in re.finditer(r"\bg_(?!sim)[A-Za-z_]\w*", line):
            errors.append(
                f"{relative(path)}:{line_number}: global variable {match.group(0)} lacks g_sim prefix"
            )


def main():
    errors = []
    files = list(production_files())
    for path in files:
        source = source_without_comments(path.read_text(encoding="utf-8"))
        lines = source.splitlines()
        check_types(path, lines, errors)
        check_members(path, source, errors)
        check_identifiers(path, source, errors)
    if errors:
        print("\n".join(errors), file=sys.stderr)
        return 1
    print(f"MultiSIM C++ naming: PASS ({len(files)} production C++ files)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
