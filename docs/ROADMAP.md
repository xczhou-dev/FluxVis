# FluxVis Roadmap

This document tracks the planned engineering milestones for **FluxVis**. Community contributions via Issues and Pull Requests are welcome on any open item.

## v0.1.0 — Core Foundations (Initial Release)
- [x] C++14 CMake project skeleton & CTest harness
- [x] Core data structures (`Volume`, `SurfaceMesh`, `Bounds`, `FrameBuffer`)
- [x] Zero-dependency VTK XML ImageData (`.vti` / `.pvti`) reader & writer
- [x] Self-contained Wavefront `.obj` exporter and uncompressed `.png` encoder
- [x] Parser bounds checks (extent validation, integer overflow guards, path traversal prevention)
- [x] GitHub Actions CI with GCC Release & Clang ASan+UBSan

## v0.3.0 — Bounded-Error Floating-Point Compression
- [ ] Bundle offline-friendly ZFP 1.0.1 static build with preserved BSD-3-Clause notice
- [ ] `fluxvis::compress` modular C++ API (`accuracy`, `rate`, `precision`, `reversible`)
- [ ] Chunked ZFP dataset manifest (`metadata.json`) reader & writer
- [ ] `fluxvis-compress` CLI (`generate`, `generate-dataset`, `compress`, `decompress`, `raw-to-vti`)
- [ ] Python codec recommendation & compression accuracy report utilities (`tools/`)

## v0.6.0 — Geometry Filters & Headless Software Renderer
- [ ] `fluxvis::filter`: Marching Tetrahedra isosurface extraction (`extract_isosurface`) & arbitrary plane slicing (`slice_plane`)
- [ ] Cell-average thresholding (`threshold_cells`), stride downsampling (`downsample`), and Z-slab extraction
- [ ] Recursive-descent expression evaluator (`evaluate_expression`) with recursion depth & math domain guards
- [ ] `fluxvis::render`: Headless software Z-buffer triangle rasterizer with Lambertian shading & Turbo/Viridis/CoolWarm colormaps
- [ ] `fluxvis-render` CLI (`render`, `stream`, `reconstruct`) with rolling window and incremental accumulation

## v0.9.0 — Distributed MPI Streaming & HPC Benchmarks
- [ ] `fluxvis-mpi-render`: Slab-partitioned & distributed-chunk MPI streaming backend
- [ ] Binary-tree depth-buffer compositing (`composite_depth_buffer`) and full-dataset overview generation
- [ ] Portable Slurm benchmark templates (`small`, `medium`, `10tb` presets) & MPI launch wrapper
- [ ] Standalone C++ integration example (`examples/minimal_pipeline.cpp`) & CMake package install config

## v1.0.0 — Security Hardening & Release Polish
- [ ] Dedicated Security CI (`ASan + UBSan + cppcheck`)
- [ ] Malformed-input security regression suite (`fluxvis_security_tests`)
- [ ] Comprehensive documentation, rendered gallery screenshots, and release packages

## Future / Community Ideas (`good first issue` candidates)
- [ ] Additional scientific colormaps (e.g., `Plasma`, `Inferno`, `Grayscale`)
- [ ] Camera azimuth/elevation CLI flags for custom view angles
- [ ] Optional OpenMP parallelization in marching tetrahedra & software rasterizer
- [ ] Dockerfile for reproducible one-command headless builds & MPI demos
- [ ] Raw binary `.raw` direct loader in `fluxvis::io`
- [ ] Fuzzing harness (`libFuzzer`) for `.vti`, `.pvti`, and `metadata.json` parsers
