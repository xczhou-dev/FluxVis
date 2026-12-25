# Security Policy

## Supported Versions

| Version | Supported |
|---|---|
| `1.x` | Yes |
| `0.x` (pre-release milestones) | Best-effort fixes on `main` |

## Reporting a Vulnerability

If you discover a memory safety issue, integer overflow, path traversal, denial-of-service vector, or any other security flaw in **FluxVis**:

1. **Do not open a public Issue** for unpatched security vulnerabilities.
2. Use **GitHub Private Vulnerability Reporting** (`Security` → `Advisories` → `Report a vulnerability`) in this repository.
3. Provide a minimal reproduction case (e.g., malformed `.vti` / `.pvti` / `.zfp` / `metadata.json` fixture, build flags, and expected vs. actual behavior).

### Response Commitments

- Initial acknowledgement within **48 hours**.
- Triage and remediation plan within **5 days**.
- Security fixes, regression tests, and patched release within **14 days** for confirmed issues.

## Built-in Security Hardening

FluxVis processes untrusted binary and XML scientific datasets in C++. The codebase enforces:

- **Checked Allocation Arithmetic**: Overflow-checked dimension multiplication (`nx * ny * nz * sizeof(T)`) and hard in-memory voxel caps across VTI, PVTI, and ZFP decoders.
- **Bounds & Extent Validation**: Strict verification of VTI/PVTI extents against `WholeExtent` before writing into volume buffers, preventing out-of-bounds heap writes.
- **Path Traversal Prevention**: Strict rejection of `..`, absolute paths, and drive-prefixed paths in `.pvti` piece sources and `metadata.json` chunk descriptors.
- **Bounded Expression Recursion**: Hard recursion depth cap (`kMaxDepth = 64`) and domain checks (`sqrt`, `log`, division-by-zero) in the pointwise expression evaluator.
- **Continuous Security CI**: Automated AddressSanitizer (ASan), UndefinedBehaviorSanitizer (UBSan), `fluxvis_security_tests`, and `cppcheck` static analysis on every push and Pull Request.
