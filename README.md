# Thor-Foundation

**极简维护 · 能力解锁 · 性能调优**
**Minimal Maintenance · Capability Unlocking · Performance Tuning**

[中文](#中文) | [English](#english) | [v0.1.0 Release / 发布说明](RELEASE.md)

## 中文

Thor-U（SM110a）的共享算力底座。复用 NVIDIA 官方工具链与计算库，按实际缺口吸收其他开发者的成熟实现；只做必要适配、能力解锁和实测调优，不重复建设运行环境。

- `foundation/`：运行时、工具链检查与大页资源管理。
- `include/`：公共 cuBLASLt 算法选择接口。
- `tests/`：资源策略测试。

独立于 Tela 和 Studio；应用可通过 PYTHONPATH 和 C++ include 使用公共接口。CUDA、cuDNN、编译器等由授权上游取得，仓库不包含厂商二进制或模型权重。`versions.json` 是验收记录，不是升级锁。优先跟踪官方更新，补充实现只在实测有价值时纳入。

预检：`python foundation/check_foundation.py --runtime <runtime> --wrapper <new-wrapper>`。无需 Tela、CMake 或 Ninja；实际头文件编译与链接检查为准。`--verify-baseline` 仅用于历史复现。CUDA 13 / GCC 13 是当前已验证的 ABI 环境，而非永久版本约束。

## English

Shared compute foundation for Thor-U (SM110a). Reuse NVIDIA's official toolchain and compute libraries, and integrate mature community implementations only where they fill real gaps. Keep adaptation minimal and tune against measured results.

- `foundation/`: runtime/toolchain checks and huge-page resource policy.
- `include/`: common cuBLASLt algorithm-selection interface.
- `tests/`: resource policy tests.

Independent of Tela and Studio. Consumers use the foundation directory on PYTHONPATH and the C++ include directory. Obtain CUDA, cuDNN and compiler components from authorized upstream sources; no vendor binaries or model weights are distributed. `versions.json` records tested versions, not upgrade locks. Follow upstream and adopt supplementary implementations only when validated.

Preflight: `python foundation/check_foundation.py --runtime <runtime> --wrapper <new-wrapper>`. No Tela/CMake/Ninja dependency. Live headers are compile/link tested; `--verify-baseline` is optional historical reproduction. CUDA 13 / GCC 13 describes the tested ABI environment, not a permanent version constraint.

## 许可 / Licensing

私人源码发布；自主代码公开许可尚未选定。保留第三方授权与署名。
Private source release; the public license for independently authored code is not yet selected. Preserve third-party licenses and attribution. See [NOTICE](NOTICE.md).
