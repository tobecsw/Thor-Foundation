# Thor-Foundation
Layer 1: shared Thor-U SM110a foundation and extensions. Does not import Tela or Studio.
- foundation/: runtime/toolchain checks and actual huge-page pool policy.
- include/: common cuBLASLt selector, optional application integration.
- tests/: resource policy tests.
Install NVIDIA/CUDA/cuDNN and compiler tools from authorized upstream distribution. No vendor binaries included. versions.json records the tested environment, not a restriction on updates.
Use this repo's foundation directory on PYTHONPATH and its include directory for C++ builds. Other engines can consume the same interfaces.

Preflight: python foundation/check_foundation.py --runtime <runtime> --wrapper <new-wrapper>. No Tela/CMake/Ninja dependencies. The live cuBLAS headers are compile/link tested; --verify-baseline is optional historical reproduction only. The CUDA 13 / GCC 13 layout is the tested ABI contract, not an exact vendor package version pin.
