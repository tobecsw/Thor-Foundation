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

当前正式签名发行：Tela 0.6.3 R6，配套 Studio 0.5.9 与 Foundation v0.1.0。可直接下载预编译包，或按固定源码补丁构建；保留 R4 回退。

Current signed release: [Tela 0.6.3 R6](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.3-r6), ABI 5, paired with official Studio 0.5.9 and unchanged Foundation v0.1.0. The prebuilt path below and the pinned external source build reproduce the same engine lineage. Keep the signed R4 pair for rollback.


| 项目 / Metric | v0.1.0 evidence |
|---|---|
| 干净克隆测试 / Clean-clone tests | Foundation 5/5; Tela 12/12; Studio 7/7 |
| Tela 完整构建 / Full build | 780.66 s; configure and linkage passed |
| 成片 / Render | 768×448, 56 frames, audio; identical output SHA256 |
| 端到端时间 / End-to-end time | 46.11 s existing engine → 46.08 s rebuilt candidate |
| 峰值 GPU 分配 / Peak GPU allocation | 23302 MiB in both runs |
| Studio 原生升级 / Native update | 0.4.11 → 0.4.12; explicit and failed-health rollback passed |

以上是现有 Thor-U 实机原配置验收，不是相对未适配官方原版的速度提升。历史局部调优覆盖 BF16/INT8/NVFP4 共20个实际矩阵规格，2个获得收益；不能据此宣称整条推理链全局最优。未验证第二台设备、全部工作流、能耗或完整恢复演练。
These results are from the original configuration on one existing Thor-U, not a speedup against an unadapted upstream engine. Historical tuning evaluated 20 BF16/INT8/NVFP4 matrix shapes; two benefited. This does not establish a global optimum, universal device support, all workflow coverage, energy results or a full recovery drill.

## 3. 准备条件 / Prerequisites

- 已可运行的 aarch64 Linux、兼容 Thor GPU 驱动和大页池；不改 OEM 驱动、系统 CUDA 或固件。 / Working aarch64 Linux, compatible GPU driver and huge-page pool; do not replace OEM driver, system CUDA or firmware.
- 授权 NVIDIA CUDA、cuBLAS、cuDNN、GCC 工具链；参考 [版本清单](foundation/versions.json) 和 [预检源码](foundation/check_foundation.py)。测试组合 CUDA 13.5.1、cuBLAS 13.11.0.59、cuDNN 9.20、GCC 13、驱动 API 13.2。 / Authorized vendor components; tested versions are a reproducible reference, not an upgrade lock.
- Python 3.11+（使用 hashlib.file_digest）、Git、CMake、Ninja、cuDNN Frontend、FFmpeg/ffprobe；Studio 原版所需 Python 依赖单独准备。 / Python 3.11+, Git, CMake, Ninja, cuDNN Frontend, FFmpeg/ffprobe and upstream Studio Python dependencies.
- 按上游 Tela / Studio 模型说明取得 H3 主模型、文本编码器、VAE、音频相关组件及所需 LoRA；本仓库不提供权重、厂商二进制或整机镜像。现有验收主路径为 INT8 DiT、NVFP4 文本编码、FP8 注意力。 / Obtain authorized H3 assets according to upstream model requirements. The tested main path uses INT8 DiT, NVFP4 text encoder and FP8 attention.
- 保证所有 GPU 任务使用同一组资源锁；已有调度器必须沿用真实锁和健康接口，不能另建锁绕过并发保护。 / All GPU jobs must use the same actual coordination locks and health endpoint on managed devices.

官方计算库来源 / Vendor sources: [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads), [cuDNN](https://developer.nvidia.com/cudnn), [cuDNN Frontend](https://github.com/NVIDIA/cudnn-frontend). Follow the authorized platform-specific installation instructions.

### Optional cuDNN 9.29 runtime / 可选 cuDNN 9.29 运行库

本机在保留CUDA 13.5.1、cuBLAS 13.11、原OEM驱动及签名Tela 0.6.3引擎的条件下，完成cuDNN 9.29.0.40独立运行库验收；热成片53.600 s。9.20仍是可复现的参考安装组合及回退版本。 / Tested as a reversible runtime option on the local THOR-U board; keep 9.20 as the reference installation and rollback. See [measured results](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md#optional-cudnn-929-runtime--可选-cudnn-929-运行库).

- 官方下载 / [Official NVIDIA ARM64 SBSA CUDA 13 package](https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2404/sbsa/libcudnn9-cuda-13_9.29.0.40-1_arm64.deb) · [official package index](https://developer.download.nvidia.com/compute/cuda/repos/ubuntu2404/sbsa/) · 500,875,726 bytes; SHA-256 `4dac0c1f9274e235cd230d607cb260fec92485bd28c09dcbb58b72e769f5e88b`.
- 保留原库完整目录，使用 `dpkg-deb -x` 解包到独立版本目录（不覆盖系统包），完整使用同版本十个cuDNN组件；验证依赖、实际加载版本及路径，先在设备空闲时隔离运行doctor和同规格成片，再手动原子切换原运行库指针。 / Extract to a separate version directory; qualify loader/doctor and matched output while idle, then use a reversible runtime pointer. Keep the original headers/compiler reference and driver unchanged during this runtime-only trial.
- [NVIDIA release notes](https://docs.nvidia.com/deeplearning/cudnn/backend/v9.29.0/release-notes.html) · [support matrix](https://docs.nvidia.com/deeplearning/cudnn/backend/v9.29.0/reference/support-matrix.html). CC 11.0 is not listed in the generic matrix; this option is supported by local measured qualification rather than a claim of universal OEM support. The signed engine release does not redistribute NVIDIA libraries.



### 推荐权重 / Recommended model assets

新安装文本编码器首推 **官方 Comfy-Org NVFP4 AWQ**。THOR-U / Tela 0.6.3 已通过原生加载、启用全部100个预缩放字段、768×448/124帧/8步冷暖两条真实成片：9.20暖态55.270秒、文本0.81秒；配套9.29实测暖态53.589秒、文本0.68秒、双50层常驻（冷却、温控与同规格见基线）。参见 [唯一详细性能基线](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md)。按固定官方文件校验SHA、原生doctor、配对签名及现场短测；兼容备选仍为INT4 W4A8或INT8 ConvRot。现役选择以运营者配置为准。

For new installations, prefer the **official Comfy-Org NVFP4 AWQ** text encoder: measured native Tela 0.6.3 on THOR-U with 100 pre-scale tensors, two real 768×448/124-frame/8-step videos, 55.270 s warm and 0.81 s text encoding with 9.20; the separately qualified 9.29 runtime achieved 53.589 s warm and 0.68 s text encoding with dual 50-layer residency (cooling and thermal details in the benchmark). See the [benchmark](https://github.com/tobecsw/Thor-Tela/blob/main/BENCHMARK.md). Verify the official file digest, native doctor, signed pairing and local short render; compatible INT4 W4A8 and INT8 ConvRot remain alternatives. Model selection is explicit.

| 用途 / Role | 文件（相对于 MODELS） / File relative to MODELS | 国外官方 / Hugging Face | 国内官方 / ModelScope |
|---|---|---|---|
| 主模型 / DiT INT8 | `diffusion_models/minimax_h3_fl2va_pruned_int8_convrot.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/diffusion_models/minimax_h3_fl2va_pruned_int8_convrot.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/diffusion_models/minimax_h3_fl2va_pruned_int8_convrot.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 官方文本首推 / Official NVFP4 AWQ | `text_encoders/qwen3vl_32b_minimax_h3_nvfp4_awq.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/4b53a35191437de05370da548e59aeabe2a5a09a/text_encoders/qwen3vl_32b_minimax_h3_nvfp4_awq.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/4b53a35191437de05370da548e59aeabe2a5a09a/text_encoders/qwen3vl_32b_minimax_h3_nvfp4_awq.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 兼容备选 / Official INT4 W4A8 | `text_encoders/qwen3vl_32b_minimax_h3_int4.safetensors` | [原作者 / Upstream](https://huggingface.co/sfumato-ai/MiniMax-H3-INT4) | — |
| 兼容备选 / Official INT8 ConvRot | `text_encoders/qwen3vl_32b_minimax_h3_int8_convrot.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/text_encoders/qwen3vl_32b_minimax_h3_int8_convrot.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/text_encoders/qwen3vl_32b_minimax_h3_int8_convrot.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 视频 VAE 质量优先 / Quality | `vae/minimax_h3_video_vae_fp16.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/vae/minimax_h3_video_vae_fp16.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/vae/minimax_h3_video_vae_fp16.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 视频 VAE 可选 / Optional INT8 | `vae/minimax_h3_video_vae_int8_convrot.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/vae/minimax_h3_video_vae_int8_convrot.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/vae/minimax_h3_video_vae_int8_convrot.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 音频 VAE / Audio | `vae/minimax_h3_audio_vae_fp32.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/vae/minimax_h3_audio_vae_fp32.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/vae/minimax_h3_audio_vae_fp32.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| 8步加速 / 8-step Turbo | `loras/minimax_h3_fl2v_turbo_8step_v1.0_comfyui_bf16.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/MiniMax-H3/blob/main/loras/minimax_h3_fl2v_turbo_8step_v1.0_comfyui_bf16.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/MiniMax-H3/resolve/main/loras/minimax_h3_fl2v_turbo_8step_v1.0_comfyui_bf16.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/MiniMax-H3) |
| Step600 可选 / Alternative Turbo | `loras/minimax_h3_turbo_v4_step600_ema_pruned_comfyui.safetensors` | [原作者 / Upstream](https://huggingface.co/drbaph/MiniMax-H3-Turbo-Lora-ComfyUI) | — |
| 可选超分 / Optional RelayVSR x2 | `diffusion_models/relayvsr_x2_lightx2v_int8_convrot.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/RelayVSR/blob/202c35eb0a5bb64b7017d5a09ea9acea87b7a081/diffusion_models/relayvsr_x2_lightx2v_int8_convrot.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/RelayVSR/resolve/202c35eb0a5bb64b7017d5a09ea9acea87b7a081/diffusion_models/relayvsr_x2_lightx2v_int8_convrot.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/RelayVSR) |
| 超分 VAE / RelayVSR VAE | `vae/relayvsr_flash_vae_x2_fp32.safetensors` | [文件 / File](https://huggingface.co/Comfy-Org/RelayVSR/blob/202c35eb0a5bb64b7017d5a09ea9acea87b7a081/vae/relayvsr_flash_vae_x2_fp32.safetensors) · [下载 / Download](https://huggingface.co/Comfy-Org/RelayVSR/resolve/202c35eb0a5bb64b7017d5a09ea9acea87b7a081/vae/relayvsr_flash_vae_x2_fp32.safetensors) | [同组织模型库 / Publisher repository](https://modelscope.cn/models/Comfy-Org/RelayVSR) |

国内入口使用表中的完整相对路径选择下载；以原发布者的文件名、尺寸和 SHA256 核对实际下载文件。官方 AWQ 参考文件：15,687,142,551 B，SHA256 `35a88d51044231fe332301d7a62aa81e3f2cba62febeb446e2c1e3e0ef76f2c6`。同组织 ModelScope 入口已核，下载文件应做同一性校验。
Use the exact relative filename at the publisher's ModelScope repository and verify size and digest of the downloaded file. The official AWQ reference is 15,687,142,551 B and the SHA-256 above. Independent authors are linked to their own upstream releases.

建议采用 INT8 DiT、首推已实机验收的官方 NVFP4 AWQ 文本编码器（首次安装仍须本机doctor与短验）、FP8 注意力、FP16 视频 VAE、FP32 音频 VAE 和单个 Turbo LoRA；Step600 与 8 步 Turbo 为两种可选配方。权重下载后运行 doctor 并生成短视频检查安装。

Start with INT8 DiT, the validated official NVFP4 AWQ text encoder (perform local doctor and short-render acceptance), FP8 attention, FP16 video VAE, FP32 audio VAE and one Turbo LoRA. Step600 and 8-step Turbo are alternative recipes. Run doctor and a short render after installation.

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

在目标 Linux 上，以有权限的普通用户运行。最新源码构建：克隆三个 main，按固定源提交进行独立重放及资格验证；历史发行路径使用下方R4/R5显式标签。 / Run as an authorized ordinary user. Current source build: clone main, replay the pinned upstream source, and qualify locally; use the explicitly paired R4/R5 tags for the historical release path.

```bash
mkdir -p "$HOME/thor-stack"
cd "$HOME/thor-stack"
git clone --branch main https://github.com/tobecsw/Thor-Foundation.git
git clone --branch main https://github.com/tobecsw/Thor-Tela.git
git clone --branch main https://github.com/tobecsw/Thor-Studio.git
git clone https://github.com/sfumato-ai/tela.git upstream-tela
```

最新 Tela 0.6.3 源码固定在 `2fad9cdcaf5e39f2874c142f259dcad89a1a098e`，使用 [外置重放与配置](https://github.com/tobecsw/Thor-Tela/blob/main/ELASTIC-RESIDENCY.md)。既有合格旧版0.6.2 R4 使用 `b714e2419016fe2b7475c354fcfda447cc5d67bd`。Studio从[官方v0.5.9](https://github.com/panxxpan/Tela-H3-Studio/releases/tag/v0.5.9)取得并验SHA256 `0e0e426df6ea28a85c227bbc990f3158a1d15fd1622e5b459c677075ca53528a`。
Current 0.6.3 source uses the pinned upstream commit above, the replayable R6 + elastic patches and matching Studio external adapter. Retain an independently qualified signed previous engine. The older published R4 source, signed package and isolated launch verification remain historical reproduction evidence.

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

## 6. 第三步：安装签名 Thor-Tela 或隔离源码构建 / Step 3: Signed package or isolated source build

### R6 签名预编译安装 / Current signed prebuilt installation

[Release](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.3-r6) ? [Engine package](https://github.com/tobecsw/Thor-Tela/releases/download/v0.6.3-r6/Thor-Tela-v0.6.3-linux-aarch64-sm110a.tar.gz) ? [Matching Studio source](https://github.com/tobecsw/Thor-Studio/tree/70a803d4658724a6fcd812c9565befde98189a31).

下载引擎包、thor-channel.json、SHA256SUMS；使用 Studio 源码中固定的公钥验签，在新目录解包。先配置 Foundation 和官方模型，完成 doctor 与短片验收。既有用户空闲时手动更新配套 launcher/adapter，再使用原签名升级按钮；保留 R4。

Download the archive, signed channel and SHA256SUMS into one directory. Use the pinned public key in the paired Studio source, then unpack into a new directory. The existing Studio manual update path accepts the same signed engine after updating the paired launcher and adapter. Keep the previous verified pair.

```bash
cd "$ROOT/Thor-Tela"
git checkout 0a849b77dac3b9af6dcdea44071c9023b691ef1d
cd "$ROOT/Thor-Studio"
git checkout 70a803d4658724a6fcd812c9565befde98189a31
DOWNLOAD=/path/to/download-directory
PACKAGE="$DOWNLOAD/Thor-Tela-v0.6.3-linux-aarch64-sm110a.tar.gz"
CHANNEL="$DOWNLOAD/thor-channel.json"
DEST="$SCRATCH/tela-0.6.3-r6"
(cd "$DOWNLOAD" && sha256sum -c SHA256SUMS)
PYTHONPATH="$ROOT/Thor-Studio/studio/adapter" python3 - "$CHANNEL" "$PACKAGE" "$DEST" <<'PY'
from pathlib import Path
import sys
from thor_studio.engine_channel import signed,unpack,QUALIFIED_RELEASES
manifest=signed(Path(sys.argv[1]).read_bytes())
assert manifest['version']=='0.6.3' and manifest['engine']==QUALIFIED_RELEASES['0.6.3']['engine']
dest=Path(sys.argv[3]);dest.mkdir()
engine=unpack(Path(sys.argv[2]),dest,manifest)
print(engine)
PY
ENGINE="$DEST/bin/tela-native"
```

R6 source defaults retain the optional elastic cache off. Enable it only in the audited native Serve profile described in the [residency guide](https://github.com/tobecsw/Thor-Tela/blob/main/ELASTIC-RESIDENCY.md); normal CLI and Studio setup use the steps below. The release archive SHA256 is `c404e19c54a514fa9bf15f107b1a78434c494006db3f442889fe21fceb070181`.

### 历史R4/R5签名安装 / Historical R4/R5 signed installation

从 [v0.6.2-r4](https://github.com/tobecsw/Thor-Tela/releases/tag/v0.6.2-r4) 下载引擎包、thor-channel.json（独立签名）和 SHA256SUMS 到同一个用户选择的空目录。v0.6.2-r4 为兼容发行标签，真实引擎版本为 0.6.2/ABI5。使用已配对 Studio 0.5.9 R4 源码仓库内固定的公钥验证，而不是信任下载包自带的公钥。

For this historical installation, check out the explicit compatible tags `adapter-v0.6.2-r5` (Thor-Tela) and `v0.5.9-r5` (Thor-Studio) in separate clean copies, rather than mixing this signed package with the latest main source; use those copies as ROOT components. and Linux OpenSSL 3 and Python 3.11+, verify against the public key pinned in the paired Studio adapter and unpack only to a new directory. The package contains upstream tokenizer/calibration/runtime resources, not model checkpoints or vendor libraries.

```bash
cd "$ROOT"
DOWNLOAD=/path/to/download-directory
PACKAGE="$DOWNLOAD/Thor-Tela-v0.6.2-linux-aarch64-sm110a.tar.gz"
CHANNEL="$DOWNLOAD/thor-channel.json"
DEST="$SCRATCH/tela-0.6.2-r4"
PYTHONPATH="$ROOT/Thor-Studio/studio/adapter" python3 - "$CHANNEL" "$PACKAGE" "$DEST" <<'PY'
from pathlib import Path
import sys
from thor_studio.engine_channel import signed,unpack,QUALIFIED_RELEASES
manifest=signed(Path(sys.argv[1]).read_bytes())
assert manifest['version']=='0.6.2' and manifest['engine']==QUALIFIED_RELEASES['0.6.2']['engine']
dest=Path(sys.argv[3]);dest.mkdir()
engine=unpack(Path(sys.argv[2]),dest,manifest)
print(engine)
PY
ENGINE="$DEST/bin/tela-native"
```

预检、Studio接入和短片测试仍需完成；初次缓存需足够磁盘，默认40GiB逻辑预算只适用于匹配的45GiB物理池。旧用户先手动更新两个外置源码适配仓库至明确的配套标签，保持原有服务参数、路径与状态；空闲后以原部署方式停止Studio、使用新版外置launcher/adapter并执行doctor、正常重启Studio，再点原「Tela 本体升级」检查并手动切换。若现有部署有独立外置配置，先备份，核对其实际引用更新后的配套文件；不要将一个旧版单文件通道覆盖成新版本。更新前保留原程序/引擎及用户状态。旧数字及R3 updater故意不发现R4。

Existing users: keep your previous program/engine and data backup, update both paired external adapter and launcher manually while idle (using your existing deployment/service arguments and paths), run doctor and restart only Studio normally, then use its existing signed engine update button. Never replace an active runtime or bypass the pairing check. Direct migration from an unchanged old launcher is intentionally not supported.

### 最新0.6.3隔离源码重放 / Current 0.6.3 isolated source replay

Use the current main source and pinned upstream commit `2fad9cdcaf5e39f2874c142f259dcad89a1a098e`; source-reference.json and prepare_sources.py verify the exact upstream tree, apply the combined external patch, and validate the final tree. Independently qualify the resulting binary and matching Studio adapter; preserve original pool and signed-channel guards.

```bash
PACKAGE="$SCRATCH/tela-build-package"
STAGE="$SCRATCH/native-verify-tela-v063"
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


## Historical published R4/R5 pairing (manual)
Use the exact existing signed Tela v0.6.2-r4 engine asset, the Thor-Tela source tag adapter-v0.6.2-r5 and Thor-Studio source tag v0.5.9-r5. Foundation v0.1.0 is unchanged. The engine channel deliberately stays on the R4 tag. On an existing install, back up and validate the exact external launcher and adapter first; retain current models/configuration and the signed previous pointer. The source-only R5 changes do not automatically install or update any engine or model. A fresh installation sets text quantization to auto and preview off; prefer the official Comfy-Org NVFP4 AWQ weight after header/doctor and short-render acceptance; use compatible upstream INT4 W4A8 or INT8 ConvRot alternatives when required. No encoder is downloaded or enabled automatically. The publicly maintained guard defaults to 8 GiB free spill space (operator opt-in floor at least 6 GiB) and dynamic protected host budgeting. No vendor or model binaries are distributed.
