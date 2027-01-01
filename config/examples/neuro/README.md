# Neurofunction composite example

This example uses the ordinary Reaper grammar plus extension directives.

    python -m reaper extensions analyze input_gate.ne.rpr stabilizer.ne.rpr
    python -m reaper extensions build code.neka.rpr
    python -m reaper extensions run code.neka.rpr --input 3

Expected result: 7 (3 * 2 + 1). The builder scans this directory, imports each source module under a deterministic alias, validates the declared Number -> Number contracts, and emits code.neka.rpr with an exported code_neka entry function.

For parallel composition, build code.necp.rpr; the included parallel_merge.cp.rpr selects sum, so the two branches return 6 and 4, producing 10 for input 3.
