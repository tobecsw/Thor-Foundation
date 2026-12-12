# Thor-Foundation
Layer 1: shared Thor-U SM110a foundation and extensions. Does not import Tela or Studio.
- foundation/: runtime/toolchain checks and actual huge-page pool policy.
- include/: common cuBLASLt selector, optional application integration.
- tests/: resource policy tests.
Install NVIDIA/CUDA/cuDNN and compiler tools from authorized upstream distribution. No vendor binaries included. versions.json records the tested environment, not a restriction on updates.
Use this repo's foundation directory on PYTHONPATH and its include directory for C++ builds. Other engines can consume the same interfaces.
