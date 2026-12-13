# Thor 完整复现指南 / Complete Thor stack reproduction

**极简维护 · 能力解锁 · 性能调优**
**Minimal Maintenance · Capability Unlocking · Performance Tuning**

> 本指南适用于已有兼容 Linux 环境的 Thor-U（aarch64 / SM110a）。这是软件栈集成指南，不是车机刷机教程或通用一键安装包。三个仓库公开可见。
>
> For Thor-U (aarch64 / SM110a) with a compatible existing Linux environment. This is a software-stack integration guide, not a firmware flashing guide or universal one-click installer. The three repositories are publicly visible.

## 1. 三个项目怎样配合 / How the three projects fit together

```text
Browser / 浏览器
    |
Thor-Studio    (UI, workflows, model selection, native updates)
    |
Thor-Tela      (H3 inference, SM110a adapter, guarded launcher)
    |
Thor-Foundation (NVIDIA libraries, resource policy, algorithm tuning)
    |
Thor-U / Blackwell SM110a
```

| 仓库 / Repository | 作用 / Role | 单独使用 / Standalone |
|---|---|---|
| [Foundation](https://github.com/tobecsw/Thor-Foundation) | 公共计算环境检查、资源策略、官方算法择优 / shared compute checks, resource policy, vendor-algorithm selection | 可独立预检；其他引擎按需接入 / independent preflight; optional consumers |
| [Tela](https://github.com/tobecsw/Thor-Tela) | 官方 Tela 的 SM110a 构建适配、H3 推理 / official Tela adaptation and H3 inference | Foundation + Tela，不需要 Studio / no Studio needed |
| [Studio](https://github.com/tobecsw/Thor-Studio) | 官方 Studio 的 Web UI 和外置桥接 / upstream UI and external bridge | 完整网页工作流需下两层 / full web workflow needs both lower layers |

Pico 是其他独立的 LLM 引擎消费者，并非这三个仓库中的 H3 生成引擎；不需要安装 Pico 才能使用 Studio。
Pico is a separate LLM consumer, not part of this three-repository H3 stack.

## 2. 当前验收效果 / Verified results

| 项目 / Metric | v0.1.0 evidence |
|---|---|
| 干净克隆测试 / Clean-clone tests | Foundation 5/5; Tela 12/12; Studio 7/7 |
| Tela 完整构建 / Full build | 780.66 s; configure and linkage passed |
| 成片 / Render | 768×448, 56 frames, audio; identical output SHA256 |
| 端到端时间 / End-to-end time | 46.11 s existing engine → 46.08 s rebuilt candidate |
| 峰值 GPU 分配 / Peak GPU allocation | 23302 MiB in both runs |
| Studio 原生升级 / Native update | 0.4.11 → 0.4.12; explicit and failed-health rollback passed |

以上是现有 Thor-U 实机验收，不是相对未适配官方原版的速度提升。历史局部调优覆盖 BF16/INT8/NVFP4 共20个实际矩阵规格，2个获得收益；不能据此宣称整条推理链全局最优。未验证第二台设备、全部工作流、能耗或完整恢复演练。
These results are from one existing Thor-U, not a speedup against an unadapted upstream engine. Historical tuning evaluated 20 BF16/INT8/NVFP4 matrix shapes; two benefited. This does not establish a global optimum, universal device support, all workflow coverage, energy results or a full recovery drill.

## 3. 准备条件 / Prerequisites

- 已可运行的 aarch64 Linux、兼容 Thor GPU 驱动和大页池；不改 OEM 驱动、系统 CUDA 或固件。 / Working aarch64 Linux, compatible GPU driver and huge-page pool; do not replace OEM driver, system CUDA or firmware.
- 授权 NVIDIA CUDA、cuBLAS、cuDNN、GCC 工具链；参考 [版本清单](foundation/versions.json) 和 [预检源码](foundation/check_foundation.py)。测试组合 CUDA 13.5.1、cuBLAS 13.11.0.59、cuDNN 9.20、GCC 13、驱动 API 13.2。 / Authorized vendor components; tested versions are a reproducible reference, not an upgrade lock.
- Python 3.11+（使用 hashlib.file_digest）、Git、CMake、Ninja、cuDNN Frontend、FFmpeg/ffprobe；Studio 原版所需 Python 依赖单独准备。 / Python 3.11+, Git, CMake, Ninja, cuDNN Frontend, FFmpeg/ffprobe and upstream Studio Python dependencies.
- 按上游 Tela / Studio 模型说明取得 H3 主模型、文本编码器、VAE、音频相关组件及所需 LoRA；本仓库不提供权重、厂商二进制或整机镜像。现有验收主路径为 INT8 DiT、NVFP4 文本编码、FP8 注意力。 / Obtain authorized H3 assets according to upstream model requirements. The tested main path uses INT8 DiT, NVFP4 text encoder and FP8 attention.
- 保证所有 GPU 任务使用同一组资源锁；已有调度器必须沿用真实锁和健康接口，不能另建锁绕过并发保护。 / All GPU jobs must use the same actual coordination locks and health endpoint on managed devices.

官方计算库来源 / Vendor sources: [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads), [cuDNN](https://developer.nvidia.com/cudnn), [cuDNN Frontend](https://github.com/NVIDIA/cudnn-frontend). Follow the authorized platform-specific installation instructions.

### 推荐权重 / Recommended model assets

以下为当前 Thor-U 搭配的公开复现建议；仅替换文本编码器为普通非 AWQ NVFP4。权重由各来源独立下载，仓库不分发权重。

Public reproduction configuration follows the existing Thor-U stack, except that the text encoder is replaced by a standard non-AWQ NVFP4 candidate. Download assets separately under their own licenses.

| 用途 / Role | 文件（相对于 MODELS） / File relative to MODELS | 来源 / Source |
|---|---|---|
| 主模型 / DiT INT8 | `diffusion_models/minimax_h3_fl2va_pruned_int8_convrot.safetensors` | [Comfy-Org](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/diffusion_models/minimax_h3_fl2va_pruned_int8_convrot.safetensors) |
| 文本编码 / Text encoder NVFP4 | `text_encoders/qwen3vl_32b_minimax_h3_nvfp4.safetensors` | [6block](https://huggingface.co/6block/MiniMax-H3-Qwen3-VL-NVFP4) |
| 视频 VAE 质量优先 / Quality | `vae/minimax_h3_video_vae_fp16.safetensors` | [Comfy-Org VAE](https://huggingface.co/Comfy-Org/MiniMax-H3/tree/main/vae) |
| 视频 VAE 可选 / Optional INT8 | `vae/minimax_h3_video_vae_int8_convrot.safetensors` | [Comfy-Org VAE](https://huggingface.co/Comfy-Org/MiniMax-H3/tree/main/vae) |
| 音频 VAE / Audio | `vae/minimax_h3_audio_vae_fp32.safetensors` | [Comfy-Org VAE](https://huggingface.co/Comfy-Org/MiniMax-H3/tree/main/vae) |
| 8步加速 / 8-step Turbo | `loras/minimax_h3_fl2v_turbo_8step_v1.0_comfyui_bf16.safetensors` | [Comfy-Org LoRAs](https://huggingface.co/Comfy-Org/MiniMax-H3/tree/main/loras) |
| Step600 可选 / Alternative Turbo | `loras/minimax_h3_turbo_v4_step600_ema_pruned_comfyui.safetensors` | [drbaph](https://huggingface.co/drbaph/MiniMax-H3-Turbo-Lora-ComfyUI) |
| 可选超分 / Optional RelayVSR x2 | `diffusion_models/relayvsr_x2_lightx2v_int8_convrot.safetensors` | [Comfy-Org/RelayVSR](https://huggingface.co/Comfy-Org/RelayVSR/tree/202c35eb0a5bb64b7017d5a09ea9acea87b7a081) |
| 超分 VAE / RelayVSR VAE | `vae/relayvsr_flash_vae_x2_fp32.safetensors` | [Comfy-Org/RelayVSR](https://huggingface.co/Comfy-Org/RelayVSR/tree/202c35eb0a5bb64b7017d5a09ea9acea87b7a081) |

建议先采用 INT8 DiT、FP8 注意力、FP16 视频 VAE、FP32 音频 VAE，以及单个 8 步 Turbo LoRA；Step600 为另一个可选配方，不默认叠加两个 Turbo LoRA。普通 NVFP4 编码器来自公开基础模型量化（约 17.86 GB），尚未在本 Thor-U 完成同口径回归，不保证与历史生成结果一致。下载后使用 doctor 检查兼容性并验证短视频、显存及质量。可选超分文件已完成下载/归档核验，不代表所有超分工作流已验收。

Start with INT8 DiT, FP8 attention, FP16 video VAE, FP32 audio VAE and one 8-step Turbo LoRA; Step600 is an alternative recipe, not a second Turbo adapter to stack by default. The standard NVFP4 encoder is a public base-model quantization (~17.86 GB), pending matched Thor-U regression. Historical output hashes are not guaranteed with this replacement. Validate with doctor and a short render. Optional RelayVSR assets were download/archive verified; this does not establish full upscale workflow validation.

### 运行库目录约定 / Runtime layout contract

```text
RUNTIME/
  cuda13/toolkit/          # nvcc, headers, runtime libraries
  cuda13/rt/lib/           # libcudart.so.13
  cuda13/compat/           # libcuda.so.1 (compatible existing driver path)
  cuda13/cublas/           # include/, lib/
  cudnn/lib/
  toolchains/gcc13/usr/    # aarch64 GCC and sysroot layout
  link-libs/               # links to selected shared libraries
  python/common/
DEPS/
  bin/cmake
  bin/ninja
  cudnn-frontend/include/
```

这些是当前预检和构建工具要求的路径契约，不是官方安装器自动生成的目录。用实际已授权安装路径完成映射，不复制冲突版本的库。具体文件要求见预检与构建契约源码。
These are the current tool layout contracts, not directories automatically created by NVIDIA installers. Map the authorized installed components to them; inspect the preflight and build contract for exact files.

## 4. 第一步：克隆三个仓库 / Step 1: Clone

在目标 Linux 上，以有权限的普通用户运行。先复现发布标签，再按上游独立更新。 / Run as an authorized ordinary user on target Linux. Reproduce the tag first, then follow upstream updates independently.

```bash
mkdir -p "$HOME/thor-stack"
cd "$HOME/thor-stack"
git clone --branch v0.1.0 https://github.com/tobecsw/Thor-Foundation.git
git clone --branch v0.1.0 https://github.com/tobecsw/Thor-Tela.git
git clone --branch v0.1.0 https://github.com/tobecsw/Thor-Studio.git
git clone https://github.com/sfumato-ai/tela.git upstream-tela
```

Tela v0.1.0 的重放来源为 `f0bdabbe66b508b3c16f17ca92e82a43e0c7db37`，需能从本地 upstream-tela 的 Git 历史获取该提交；工具自动按来源清单重放，不需要魔改官方仓库。Studio 原版从 [官方发布页](https://github.com/panxxpan/Tela-H3-Studio/releases) 获取，建议先复现验收过的 0.4.12（升级对照 0.4.11）。
The Tela source reference is the commit above; it must exist in the local upstream Git history. Source replay applies the verified patch without changing the official checkout. Obtain official Studio separately; start with tested 0.4.12 for reproduction.

## 5. 第二步：预检 Foundation / Step 2: Foundation preflight

下面是路径模板；替换为实际存在的绝对路径。不要直接复制别人的硬件配置。 / Replace all sample paths with your actual absolute paths.

```bash
cd "$HOME/thor-stack"
ROOT="$PWD"
RUNTIME=/path/to/shared-runtime
DEPS=/path/to/build-deps
SCRATCH=/path/to/writable-scratch
GPU_LOCK=/path/to/existing-gpu-lock
PIPELINE_LOCK=/path/to/existing-pipeline-lock
HEALTH_URL=http://127.0.0.1:8081/health
mkdir -p "$SCRATCH"
python3 "$ROOT/Thor-Foundation/foundation/check_foundation.py" \
  --runtime "$RUNTIME" --wrapper "$SCRATCH/g++-thor"
```

预检生成新的编译器 wrapper，不覆盖现有运行环境。锁文件必须存在且由所有 GPU 消费者共同使用。专用测试设备若没有现有调度器，才可使用构建工具的 `--standalone`，仍需共享有效锁。
Preflight creates a new compiler wrapper without replacing the runtime. Lock files must exist and be shared. Use `--standalone` only on a dedicated test board with coordinated workloads.

## 6. 第三步：构建 Thor-Tela / Step 3: Build Tela

```bash
PACKAGE="$SCRATCH/tela-build-package"
STAGE="$SCRATCH/native-verify-tela-v010"
python3 "$ROOT/Thor-Tela/prepare_build_workspace.py" \
  --foundation "$ROOT/Thor-Foundation" \
  --repo "$ROOT/upstream-tela" --output "$PACKAGE" --stage "$STAGE"

python3 "$PACKAGE/build_components.py" "$STAGE" \
  --stage-root "$SCRATCH" --runtime "$RUNTIME" --deps "$DEPS" \
  --gcc-wrapper "$SCRATCH/g++-thor" \
  --gpu-lock "$GPU_LOCK" --pipeline-lock "$PIPELINE_LOCK" \
  --health-url "$HEALTH_URL"

ENGINE="$STAGE/tela-build/tela"
cat "$STAGE/full-validation.json"
```

使用新的 PACKAGE、STAGE 和 wrapper 路径，避免覆盖已有文件。确认 full_build 为 true、链接通过、哈希与构建回执一致。候选二进制不会自动替换生产引擎。保持上游运行所需的资源、presets 与依赖可访问。
Use fresh paths. Verify the full-build receipt, linkage and binary hash. The candidate is not automatically deployed; keep required upstream resources/presets and dependencies accessible.

## 7. 第四步：接入 Studio / Step 4: Connect Studio

```bash
STUDIO=/path/to/writable-official-studio-release
MODELS=/path/to/h3-model-library
FFPROBE=/path/to/ffprobe
STATE=/path/to/studio-state
OUTPUT=/path/to/output
SPILL=/path/to/spill
CACHE=/path/to/cache

python3 "$ROOT/Thor-Studio/studio/deploy_studio.py" \
  --foundation "$ROOT/Thor-Foundation" \
  --tela-launcher "$ROOT/Thor-Tela/runtime/engine_launch.py" \
  --studio "$STUDIO" --runtime "$RUNTIME" --engine "$ENGINE" \
  --models "$MODELS" --ffprobe "$FFPROBE" \
  --gpu-lock "$GPU_LOCK" --pipeline-lock "$PIPELINE_LOCK" \
  --state "$STATE" --output "$OUTPUT" --staging "$OUTPUT/.thor-staging" \
  --spill "$SPILL" --cache "$CACHE" --port 18902
```

不加 `--serve` 时先完成隔离配置并运行 doctor。通过后使用相同命令并追加 `--serve`，打开 `http://127.0.0.1:18902/`。默认只监听本地，远程访问需要独立配置受保护的代理或 SSH 转发。Studio 目录应由非特权服务用户拥有；输出和 staging 必须位于同一文件系统。不要覆盖生产目录。
Without `--serve`, configure the isolated checkout and run doctor first. On success, repeat with `--serve` and open localhost:18902. Use a protected proxy or SSH forwarding for remote access. The native release directory must be writable by the unprivileged service account. Output and staging must share a filesystem.

## 8. 验收及后续升级 / Step 5: Verify and maintain

先确认 doctor 识别 SM110a、模型齐全；用相同模型、LoRA、种子、分辨率和步数生成短视频，核对帧数、音频、质量、时间及大页释放。需要能力未通过验收时，不强行开启 FP4 注意力、实验量化、超分等路径。
Check doctor, model availability, SM110a, and a short render using matched model, LoRA, seed, resolution and steps. Verify frames, audio, quality, elapsed time and resource release. Do not enable unvalidated capabilities.

Foundation 跟踪 NVIDIA；Tela 使用 `refresh_tela.py` 独立重放更新、隔离构建和回归；Studio 通过原生 updater 和外置 supervisor 更新。依赖变更单独验收。不需要三层每次同时重编，不自动降级，不设置不必要版本锁。
Follow NVIDIA in Foundation, use Tela's refresh/rebuild/regression workflow, and use Studio's native updater with its external supervisor. Validate dependency changes separately; no unnecessary coordinated rebuild or version lock.

## 9. 许可和边界 / Licensing and limits

上游项目各自许可证适用（Tela BSL 1.1、Studio Source-Available Community License 1.0、Pico MIT 声明）；独立代码公开授权待定。公开可见不等于无限制开源授权。本指南已按仓库实际 CLI 核对，但没有在第二台空白设备执行完整安装；缺失的运行库、模型资产以及平台适配需自行合法获取和核验。
Upstream licenses remain applicable. Independent-code public licensing is undecided. Public visibility does not grant an unrestricted open-source license. Commands are checked against the actual CLI, but this guide has not been executed end-to-end on a second blank device; obtain and validate platform-specific dependencies and model assets separately.
