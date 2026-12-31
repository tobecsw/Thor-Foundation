# Thor-Foundation

**[下载正式发行 / Download Tela 0.6.3 R6](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.3-r6)** ? [ARM64 SM110a package](https://github.com/tobecsw/Thor-Tela/releases/download/v0.6.3-r6/Thor-Tela-v0.6.3-linux-aarch64-sm110a.tar.gz) ? [安装指南 / Setup](https://github.com/tobecsw/Thor-Foundation/blob/main/GETTING-STARTED.md) ? [源码构建 / Source build](https://github.com/tobecsw/Thor-Tela/blob/main/ELASTIC-RESIDENCY.md). Foundation v0.1.0 remains the shared runtime and preflight.


**当前验证 / Current validated stack (2026-12-31):** Foundation v0.1.0 remains the shared native toolchain and resource foundation for the latest Tela 0.6.3 elastic video/still workflow. 本机沿用45GiB池与原工具链、资源保护；本层此次更新是配套文档。 [性能基线 / Benchmark](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md) · [完整部署 / Setup](GETTING-STARTED.md).


**运行库新实测 / Optional cuDNN 9.29 runtime (2026-12-31):** 在同一正式签名0.6.3引擎和45GiB池/40GiB逻辑预算下，768×448 / 124f / 8步 / 立体声新提示词热成片 **53.600 s**，本机正式loader已验；保留9.20兼容安装与回退。 / Qualified on the tested board, with the original 9.20 reference and rollback retained. [性能与兼容选择 / Measurements and runtime option](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#optional-cudnn-929-runtime--可选-cudnn-929-运行库).

**官方 AWQ 新里程碑 / Official NVFP4 AWQ verified (2026-12-31):** 原生55.270秒热成片（768×448/124f/8步/立体声），主DiT与文本各50层常驻。/ 55.270 s warm video, full dual 50-layer residency. [性能基线 / Benchmark](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#official-nvfp4-awq--%E5%AE%98%E6%96%B9-awq-%E5%AE%9E%E6%9C%BA%E9%AA%8C%E6%94%B6) · [官方下载 / Model sources](https://github.com/tobecsw/Thor-Foundation/blob/main/GETTING-STARTED.md#%E6%8E%A8%E8%8D%90%E6%9D%83%E9%87%8D--recommended-model-assets).

**官方 AWQ + cuDNN 9.29 最新实测 / Official AWQ + cuDNN 9.29 (2026-12-31):** 同规格新提示词热成片 **53.589 s**，主DiT与官方AWQ文本各50层常驻（768×448/124f/8步/立体声）。/ Verified warm generation with dual 50-layer residency. [实测与冷却口径 / Benchmark and cooling protocol](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#official-awq-cudnn-929).

## 版本演进 / Version evolution

| 日期 / Date | 版本 / Version or source | 主要进展 / Highlights |
|---|---|---|
| 2026-12-31 | [Official AWQ + cuDNN 9.29](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#official-awq-cudnn-929) | 双常驻直连验收 / Dual-resident model qualification · **53.589 s warm** |
| 2026-12-31 | [cuDNN 9.29 runtime qualification](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#optional-cudnn-929-runtime--可选-cudnn-929-运行库) | 可逆运行库实机验收 / Reversible runtime qualification · 53.600 s warm |
| 2026-12-31 | [Tela 0.6.3 R6 signed release](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.3-r6) | 正式签名发行、预编译 SM110a、配套更新与回退 / Signed prebuilt engine and paired update/rollback |
| 2026-12-31 | [官方AWQ验收 / Official AWQ](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#official-nvfp4-awq--%E5%AE%98%E6%96%B9-awq-%E5%AE%9E%E6%9C%BA%E9%AA%8C%E6%94%B6) | 首推权重与双源下载指引 / Qualified model guidance and publisher links · 55.270 s warm |
| 2026-12-31 | [Elastic stack compatibility](https://github.com/tobecsw/Thor-Tela/blob/main/ELASTIC-RESIDENCY.md) | 保留共享环境并配套双常驻 / Existing runtime, elastic integration |
| 2026-12-31 | [Official NVFP4 AWQ recipe](https://github.com/tobecsw/Thor-Foundation/commit/73436e3493403e36ba005766926a016bd51b2d9b) | 官方模型配置指引 / Model guidance |
| 2026-12-30 | [R5 shared setup](https://github.com/tobecsw/Thor-Foundation/commit/dc391d72c1ff1dc356919b5ea5cbbb0296863978) | 配套安装 / Shared runtime |
| 2026-12-30 | [R4 compatibility](https://github.com/tobecsw/Thor-Foundation/commit/16746d5a279386535a2d318c6b4cd4799bcad5b6) | 编译链接预检与回退 / Preflight and rollback |
| 2026-12-13 | [v0.1.0](https://github.com/tobecsw/Thor-Foundation/releases/tag/v0.1.0) | 三层解耦 / Native foundation · 24/24全栈测试 / stack checks；历史全量编译780.66 s |


维护记录格式 / Update-record format: 日期 · 版本或提交链接 · 修改内容 · 实测性能（仅有实测时，链接唯一基线）。 / Date · version/commit · changes · measured performance when available (link the single benchmark).

**极简维护 · 能力解锁 · 性能调优**
**Minimal Maintenance · Capability Unlocking · Performance Tuning**

[中文](#中文) | [English](#english) | [Thor-H3 总入口 / Project hub](https://github.com/tobecsw/Thor-H3) | [v0.1.0 Release / 发布说明](RELEASE.md)

## 先看这里 / Start here

第一层：算力基础设施。它负责让 Thor-U 的原厂 NVIDIA 计算库被上层正确、安全地复用，不是一个独立模型推理软件。

Layer 1 — compute infrastructure. Makes authorized NVIDIA libraries reusable by applications on Thor-U; it is not a standalone model inference engine.

**当前效果 / Verified results:** 5/5 资源策略测试通过；官方库真实编译/链接预检通过。历史20个矩阵规格择优中2个有收益（BF16 最大1.116×、INT8 最大1.076×），并非全局最优。

5/5 resource tests and live header compile/link preflight passed. Historical 20-shape tuning found improvements in two cases (up to 1.116× BF16 and 1.076× INT8), not a global optimum.

**完整搭配 / Full stack:** [Thor-Foundation](https://github.com/tobecsw/Thor-Foundation) → [Thor-Tela](https://github.com/tobecsw/Thor-Tela) → [Thor-Studio](https://github.com/tobecsw/Thor-Studio)。底座 → 引擎 → 网页应用；foundation → inference → web UI. Foundation 可独立使用，Tela 不依赖 Studio；要完整网页生成，三个仓库都需要。 Foundation works independently; Tela needs no Studio; the complete web stack uses all three.

**[完整复现教程 / Complete setup guide](GETTING-STARTED.md)** — 从克隆、环境预检、编译到网页启动。 Clone, preflight, build, launch and verify. 需另行准备兼容 Linux、官方运行库和模型资产，不是一键整机安装包。 Compatible Linux, vendor runtime and model assets are separate prerequisites.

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

源码公开可见；自主代码公开许可尚未选定。保留第三方授权与署名。
Publicly visible source; the public license for independently authored code is not yet selected. Preserve third-party licenses and attribution. See [NOTICE](NOTICE.md).


Historical published paired installation: [Thor-Tela 0.6.2 R4](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.2-r4) · [Thor-Studio 0.5.9 R4](https://github.com/tobecsw/Thor-Studio/releases/tag/v0.5.9-r4) · [安装 / Setup](https://github.com/tobecsw/Thor-Foundation/blob/main/GETTING-STARTED.md)。Foundation sharing runtime/preflight remains v0.1.0; no new Foundation runtime version is claimed.
