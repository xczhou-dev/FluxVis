## Summary

<!-- Briefly explain what this PR changes and why. -->

Closes #

## Changes

- [ ] Core library (`include/fluxvis/`, `src/core/`)
- [ ] CLI / MPI applications (`src/apps/`)
- [ ] Security hardening / parser validation
- [ ] Tests (`tests/`)
- [ ] Tools / Benchmarks (`tools/`, `benchmarks/`)
- [ ] Documentation (`README.md`, `docs/`)

## Verification Checklist

- [ ] Built cleanly with C++14 (`cmake --build build`)
- [ ] `ctest --test-dir build --output-on-failure` passes (including `fluxvis_security_tests`)
- [ ] Tested with `-DFLUXVIS_ENABLE_SANITIZERS=ON` (ASan + UBSan) with zero errors
- [ ] No external graphics runtime dependencies (OpenGL/VTK/X11) introduced
- [ ] Documentation updated if public API or CLI flags changed
