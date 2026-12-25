# FluxVis

[![License](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)
[![C++14](https://img.shields.io/badge/C%2B%2B-14-brightgreen.svg)]()
[![CI](https://github.com/xczhou-dev/FluxVis/actions/workflows/ci.yml/badge.svg)](https://github.com/xczhou-dev/FluxVis/actions/workflows/ci.yml)

**FluxVis** 是一个轻量级、零外部图形栈依赖的 C++ 科学数据压缩与分布式流式可视化库，面向无头（Headless）服务器与大规模 HPC 集群环境。

> 当前版本：`v0.1.0`（核心数据结构与零依赖 VTI/PVTI/OBJ/PNG I/O 基础模块）。完整开发计划与开放贡献任务请参见 [docs/ROADMAP.md](docs/ROADMAP.md)。

## 项目目标

- **零图形栈依赖**：不依赖 ParaView、VTK、OpenGL、EGL、OSMesa、X11 或 libpng。
- **可控误差浮点压缩**：集成 ZFP 分块压缩与误差界验证（计划于 `v0.3.0` 合入）。
- **纯 C++ 几何滤镜与软件光栅化**：等值面、切片、阈值、表达式求值与带光照软件渲染器（计划于 `v0.6.0` 合入）。
- **大规模 MPI 分布式流式渲染**：分块并行处理 + 二叉树深度合成 + 通用 Slurm 基准测试（计划于 `v0.9.0` 合入）。
- **内存与解析安全优先**：针对不可信科学数据文件内置溢出保护、边界校验、路径穿越防护与 ASan/UBSan 安全 CI（详见 [SECURITY.md](SECURITY.md)）。

## 快速构建与测试（v0.1.0）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

启用 AddressSanitizer + UndefinedBehaviorSanitizer 运行测试：

```bash
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DFLUXVIS_ENABLE_SANITIZERS=ON
cmake --build build-san -j
ctest --test-dir build-san --output-on-failure
```

## 参与贡献

欢迎通过 Issue 与 Pull Request 参与开发！请查看 [CONTRIBUTING.md](CONTRIBUTING.md) 与 [docs/ROADMAP.md](docs/ROADMAP.md)，关注带有 `good first issue` 标签的任务。

## 开源协议

本项目基于 [Apache License 2.0](LICENSE) 开源。
