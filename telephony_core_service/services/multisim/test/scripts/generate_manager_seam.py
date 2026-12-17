#!/usr/bin/env python3
"""Generate fail-closed declarations at the explicitly partial ISimManager seam."""

import sys as _sys
from pathlib import Path as _Path
_TEST_ROOT = next(p for p in _Path(__file__).resolve().parents if (p / "scripts/_paths.py").is_file())
_sys.path.insert(0, str(_TEST_ROOT / "scripts"))
from _paths import TEST as _TEST, CORE as _CORE, REPO as _REPO
import argparse
import hashlib
from pathlib import Path
import re
import textwrap

HERE = (_TEST / 'framework/internal/host/primary')
CORE = _CORE


def generate(replacement=False):
    source = CORE / 'interfaces/innerkits/include/i_sim_manager.h'
    text = re.sub(r'/\*.*?\*/|//[^\n]*', '', source.read_text(), flags=re.S)
    methods = re.findall(r'virtual\s+([^;{}]+?)\s+(\w+)\s*\((.*?)\)\s*=\s*0\s*;', text, re.S)
    if len(methods) != text.count('virtual'):
        raise RuntimeError('Unparsed ISimManager declaration; inspect the seam generator')
    if replacement:
        lines = ['// SPDX-License-Identifier: Apache-2.0',
                 '// Generated Host-only fallback from the current ISimManager.',
                 '#pragma once', '#include <cstdio>', '#include <cstdlib>', '#include "i_sim_manager.h"',
                 'namespace OHOS::Telephony::MultiSim::Test {',
                 '/** @brief Terminates any call to an operation outside this Host replacement slice. */',
                 'class UnmigratedSimManager : public ISimManager {', 'public:']
        for returns, name, args in methods:
            args = re.sub(r'\s*=\s*false\b', '', re.sub(r'\s+', ' ', args).strip())
            signature = '    ' + re.sub(r'\s+', ' ', returns).strip() + ' ' + name + '(' + args + ') override'
            lines += ['    /** @brief Rejects the unmapped call without changing caller outputs. */',
                      *textwrap.wrap(signature, width=120, subsequent_indent='        ', break_long_words=False),
                      '    {', f'        Reject("{name}");', '    }']
        return '\n'.join(lines + ['private:', '    /** @brief Writes the unmapped method before aborting.',
            '     * @param[in] method Method name from the current interface.',
            '     */', '    [[noreturn]] static void Reject(const char *method)', '    {',
            '        std::fprintf(stderr, "Unmigrated ISimManager method: %s\\n", method);',
            '        std::abort();', '    }', '};', '}']) + '\n'
    lines = ['// Generated from real ISimManager; unsupported calls throw, never fabricate business results.',
             '// Interface SHA256: ' + hashlib.sha256(source.read_bytes()).hexdigest(),
             '#pragma once', '#include "i_sim_manager.h"', '#include <stdexcept>',
             'namespace PrimarySlotHost {', 'using namespace OHOS::Telephony;', 'using OHOS::sptr;',
             'class UnscriptedSimManager : public OHOS::Telephony::ISimManager {', 'public:']
    for returns, name, args in methods:
        args = re.sub(r'\s*=\s*false\b', '', re.sub(r'\s+', ' ', args).strip())
        lines += ['    ' + re.sub(r'\s+', ' ', returns).strip() + ' ' + name + '(' + args + ') override',
                  '    { throw std::logic_error("ISimManager seam: unexpected ' + name + '"); }']
    return '\n'.join(lines + ['};', '}']) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--replacement', action='store_true')
    options = parser.parse_args()
    destination = (_TEST / 'framework/internal/host/primary/unscripted_sim_manager.h')
    if options.replacement:
        destination = HERE.parent / 'replacement/unmigrated_sim_manager.h'
    generated = generate(options.replacement)
    if options.check:
        if destination.read_text() != generated:
            raise SystemExit('ISimManager seam drift; regenerate after interface review')
    else:
        destination.write_text(generated)
