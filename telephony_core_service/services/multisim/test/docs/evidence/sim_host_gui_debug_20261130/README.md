# SIM Host GUI debug evidence 2026-11-30

- `legacy-function-breakpoint.log`: real function hit, backtrace, `slotId=1`, exit 0.
- `legacy-line-breakpoint.log`: real production file line 518 resolves and hits.
- `legacy-image-lookup.log`: ELF/DWARF CompileUnit and line source.
- `legacy-business-chain.log`: ten production-stage breakpoints after Core business admission.
- `legacy-step-into.log`: source-level Step Into from Core into Manager and Controller.
- `legacy-no-lto-blocked.log`: existing Host product-symbol link blocker for O0/no-LTO.
- `legacy-editor-symbols.json`: Prepare source and line provenance for Legacy.
- `target-editor-symbols.json`: Prepare source and line provenance for Target.
- `legacy-debug.json`, `target-debug.json`: fresh CLI debugger runs.
- `hot-performance.json`: five-sample Legacy/Target hot run.
- `legacy-prepare.json`, `target-prepare.json`: real Prepare Testing Panel results.
- `legacy-full.json`, `target-full.json`, `both-oracle.json`: final Host regressions.
- `validation-summary.json`: final status and GUI boundary.

The GUI was not operated. These logs are CLI/CodeLLDB-equivalent evidence and
do not claim Windows Testing-panel interaction.

