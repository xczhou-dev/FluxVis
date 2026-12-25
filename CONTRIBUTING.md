# Contributing to FluxVis

Thank you for your interest in contributing to **FluxVis**!

## Development Workflow

1. Fork the repository and create a feature branch (`git checkout -b feat/my-feature`).
2. Build with tests enabled:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DFLUXVIS_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

3. Run the full CLI & Python integration test suite:

```bash
./scripts/run_tests.sh
```

4. Keep C++ code compliant with **C++14** and avoid introducing external runtime dependencies (such as OpenGL, X11, VTK, or libpng) into `fluxvis_core`.

## Pull Request Guidelines

- Add or update unit tests under `tests/` for any API or algorithm change.
- Update `README.md` or `benchmarks/README.md` when adding CLI flags or benchmark options.
- Ensure all CI checks pass before requesting a review.

## License

By contributing to FluxVis, you agree that your contributions will be licensed under the [Apache License 2.0](LICENSE).
