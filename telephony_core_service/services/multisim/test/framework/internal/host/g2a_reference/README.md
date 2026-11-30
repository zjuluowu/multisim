# G2a historical Host reference

This directory is compiled only into `sim_g2a_query_test` for the read-only G2a
attachment checkpoint. It is **not** the production `CoreServiceSim` implementation
used by `sim_primary_slot_real_test`.

For Legacy Primary debugging, use:

`telephony_core_service/services/core/src/core_service_sim.cpp`

For G2a query debugging, use `sim_g2a_query_test`. The normal VS Code clangd and
workspace search indexes deliberately exclude this reference directory to
prevent duplicate `CoreServiceSim` definitions from routing production breakpoints
to the wrong ELF.
