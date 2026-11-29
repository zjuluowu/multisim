# SIM Host efficiency evidence 2026-11-29

This directory records the current-main performance and correctness handoff for
`65a923d8bd056e49e2899ddb580df58898d55b58`, followed by P1
`8c86d0b42e5231b52adb69a9c8def773b8529268` and P2
`a2376b869e2746632ec1f94bc6b984d1db6067da`.

| Evidence | Result |
| --- | --- |
| `environment.json` | Exact WSL, filesystem, CPU, compiler, editor and extension baseline |
| `performance-summary.json` | P50/P90/P95 and explicit `GUI_NOT_RUN` / `LLD_BLOCKED` status |
| `target-verify-before-*.json` | 20 valid Target Verify hot samples before P1/P2 |
| `target-developer-before-*.json` | 20 valid Target Developer DrvFS hot samples |
| `target-ext4-build-*.json` | 20 valid ext4 Developer no-change build samples |
| `target-run-after-samples.json` | 20 valid direct pre-task plus ELF Target samples |
| `legacy-run-after-*.json` | 20 valid warmed Legacy pre-task plus ELF samples |
| `target-debug-*.json` | 20 LLDB runs with first production breakpoint timing |
| `multisim-p2-*.json` | One test CPP, one production CPP and one header incremental rebuild |
| `target-full.json` | 281 Target cases and all Target full-gate commands PASS |
| `legacy-full.json` | 152 raw Host cases PASS; CI admission FAIL for four missing primary-evidence rows |
| `both-oracle.json` | 24 backend executions, 12 frozen scenarios, Oracle differences 0 |
| `asan.json`, `tsan.json` | Fresh WP-05 16/16 sanitizer runs |
| `developer-*-cold.json` | Developer first-build DrvFS/ext4 comparison |

LLD produced no usable binary because this image does not contain `ld.lld`;
Clang returned `invalid linker name in argument '-fuse-ld=lld'`. The controlled
experiment was reverted without changing the Gold linker configuration.

No Windows GUI action was automated. CLI/TestMate-equivalent measurements,
XML discovery and batch LLDB evidence do not imply VS Code GUI acceptance.
