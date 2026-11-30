# 12 — 首次工作区审计报告（READ_ONLY 审计，2026-11-30）

> 审计对象：`E:\AI-Tools\AvatarForge_Starter_Pack`（Git `master`，0 提交，无远端）
> 审计模式：只读。本轮仅执行了两项有授权的写操作：① 本仓 Git local 身份改为 noreply；② 新建本文件。未安装软件、未下载模型、未触碰 PAE 仓库、未提交。
> 证据标注：**[已验证]** = 本机实测或官方源确认；**[判断]** = 基于资料的工程推断；**[假设]** = 尚未验证。

---

## 1. 项目理解

### 1.1 两个项目的关系

| | 老项目 Procedural Avatar Engine（PAE） | 新项目 AvatarForge |
|---|---|---|
| 定位 | 程序化 SDF 人体生成 + Android GLES 运行时 | 可控 3D 角色资产生成、定制、驱动与呈现 |
| 几何来源 | 单一程序化路线（Mode 0/3/4/5，PAHT 模板） | 多来源（MHR / 外部资产 / 图像生成 / 程序化）统一经 Asset Compiler 进 `AvatarPackage` |
| 与对方关系 | AvatarForge 的**前身与经验来源**；不是父仓库 | 相当于 PAE 换路线后的**另一个版本**，独立仓库、独立 ABI |

**本地路径实况 [已验证]**

| 路径 | 性质 | Git 状态 |
|---|---|---|
| `C:\Users\Giant\Desktop\GITCODE\Procedural Avatar Engine` | **活跃工作副本**（根目录堆放 2026-11-27～11-30 的报告/截图，最新 11-30 16:28） | `.git` 为**空目录**，`git` 报"not a git repository"——**不是有效仓库** |
| `E:\AI-Tools\ProceduralAvatarEngine-poc-sm` | **真实独立 clone** | 分支 `poc-sm/shape-model-v2`，HEAD `89f9a0d`，远端 `github.com/Vin535LFJ/ProceduralAvatarEngine` |
| `E:\AI-Tools\AvatarForge_Starter_Pack` | 新项目 | `master`，0 提交，无远端，全部 untracked |

两处 PAE 目录均**无 LICENSE 文件 [已验证]**。因此 `07_PAE_REUSE_LEDGER.md` 的策略（只迁思想、不拷代码）不仅是架构选择，也是法律上的必要条件。

### 1.2 AvatarForge 要解决的问题

把"可控 3D 角色"当作一等产品资产：先让现成高质量 GLB（写实 + 卡通两个样板）进入新运行时并 360° 可见，再分 Profile 做材质与 Rig/表情驱动，最后才接单图生成与神经渲染。与 PAE 的本质区别：渲染器只认一个 `AvatarPackage` 入口，不再为每种几何来源维护一条运行时；写实与风格化共享运行时但材质模型分开。

硬约束：保留可编辑数据（网格/UV/材质/骨骼/权重/Morph）；Desktop 与 Android 共用同一 Runtime/Shader 语义；AI 全部离线；外部资产必须有 provenance。

---

## 2. 文档与架构一致性

### 2.1 冲突（列出，未改文档）

| # | 冲突 | 位置 A | 位置 B | 说明 / 建议 |
|---|---|---|---|---|
| C1 | glTF reader 的 C++ 标准前提 | `03_TECHNICAL_PLAN.md:30` 列 `fastgltf` 为候选并要求 C++17；`DEC-002` 锁 C++17 | **[已验证]** fastgltf 主线已转 C++20（唯一依赖 simdjson 亦要 C++17/20），官方说明"需 C++17 请用 v0.9.x"（冻结线） | 候选实际只剩 cgltf（C99）与 fastgltf v0.9.x。若要用 fastgltf 新版须把 DEC-002 升 C++20 + VS 2022，属架构决策 |
| C2 | Desktop GLES 上下文表述 | `02_FINAL_ARCHITECTURE.md:124`"ANGLE/EGL/窗口库通过 Spike 选型" | **[已验证]** 本机 `System32` 无 `libEGL.dll`/`libGLESv2.dll`，无 Khronos ICD；Windows 原生只有 WGL 桌面 GL | "EGL Spike"在 Windows 上就是"ANGLE Spike"，没有第二个候选。建议 S0-03 改写为"ANGLE(D3D11 后端) vs 原生 WGL"对照 |
| C3 | Sprint 交付物口径 | `04_PHASES_AND_GATES.md:24-29`（写实人体 + 卡通 GLB） | `11_FIRST_SPRINT.md:22-24`（静态 PBR + skinned/morph GLB + 5 截图）；`prompts/08`（角色样板候选清单） | 默认以 `11` 为准：功能验证用 Khronos 样例，角色样板只做候选清单 |
| C4 | Git 提交身份 | 仓库 local config 曾为 `fangjun <lifangjun@mgtv.com>` | 用户规则：必须用 `Vin535LFJ <169535939+Vin535LFJ@users.noreply.github.com>` | **已解决**：本仓 local 已改 noreply，全局未动 [已验证] |
| C5 | PAE 链接锚点 | `07_PAE_REUSE_LEDGER.md:45-49` 五个链接指向 `blob/poc-sm/shape-model-v2/` | 分支会漂移；C 盘目录非仓库 | 低优先级：建议改为 commit SHA（当前 `89f9a0d`）锁定 |
| C6 | README 推荐目录 | `README.md:38` 推荐 `E:\AI-Projects\AvatarForge` | 实际在 `E:\AI-Tools\AvatarForge_Starter_Pack` | 需用户裁决（见 §8 D4） |

### 2.2 遗漏

| # | 遗漏 | 影响 / 建议 |
|---|---|---|
| G1 | 未定义 GLB 导入的坐标系/单位/朝向约定（glTF 米、+Y up、+Z forward；MHR 厘米） | P1 Gate"无反向坐标"缺对照标准。P0 在 manifest 草案中定义内部约定：米、+Y up、+Z forward、glTF 坐标系原样导入 |
| G2 | 未定义 Shader 语言与版本基线 | P0 定为 GLSL ES 3.00（GLES 3.0 最低共同线） |
| G3 | Android 目标设备未列 | 本机在线真机 nunai_max = Android 8.1 / Mali-T860 GLES 3.2 / 2 GB RAM，属低端；需明确它是 P4 的"最低档"还是"淘汰档" |
| G4 | README 目录树列出 `build/`，`.gitignore` 忽略 `/build/` | 目录树应标注"构建产物，不入库" |
| G5 | P1 Gate"无错骨骼"缺量化标准 | 建议：bind pose 蒙皮结果与源顶点最大偏差 < 1e-4 m；权重和 ∈ [0.999, 1.001]；inverse bind matrices 行列式 > 0 |
| G6 | 未提 sRGB 双重解码陷阱（PAE 实测：`GL_SRGB8_ALPHA8` + shader `pow(2.2)` 过红） | P1 材质验收加确定性测试：灰阶 0.5 贴图 → 屏幕像素 ≈ 0.5 |

### 2.3 过早设计（建议推迟）

- `.avpkg` 目录布局与 `manifest.json` 字段（`02:86-104`）→ P3/P4；P1 只需 GLB 直载 + provenance JSON。
- `avatarforge-assetc` 四条子命令（`03:98-109`）→ P1 先做 viewer 的 `--inspect`。
- LOD / ASTC-ETC2 / meshlets → P4。
- DQS vs LBS 对比 → P3；P1 蒙皮路径只需预留可替换蒙皮函数接口。

---

## 3. 开发环境审计

| 项 | 状态 | 实测值 | 备注 |
|---|---|---|---|
| OS | 已确认 | Windows 10.0.26300（Win 11 内核） | |
| CPU | 已确认 | Intel i9-14900HX，24 核 / 32 线程 | |
| 内存 | 已确认 | 31.73 GB DDR5-5600（16+16） | |
| GPU 独显 | 已确认 | NVIDIA RTX 4060 Laptop，8188 MiB，驱动 560.94 | nvidia-smi 实测 |
| GPU 核显 | 已确认 | Intel UHD Graphics（Raptor Lake-S），驱动 32.0.101.6881 | 双 GPU：Viewer 需显式选适配器 |
| 虚拟显示适配器 | 已确认 | GameViewer Virtual Display Adapter | 可能干扰默认适配器选择 |
| Vulkan 运行时 | 已确认 | 1.4.304 | 可选后端，本项目不必要 |
| 桌面 OpenGL 驱动版本 | **未确认** | NVIDIA 560.94 理论支持 GL 4.6；本会话无 GL 上下文无法实测 | P0 Spike 顺带打印 |
| **桌面 EGL / GLES** | **缺失** | `System32` 无 `libEGL.dll`、`libGLESv2.dll`；无 Khronos ICD | **唯一硬缺口**，必须靠 ANGLE |
| MSVC | 已确认 | VS 2019 Community 16.11.45，MSVC 14.29.30133（x64 `cl.exe` 存在） | `cl` 不在 PATH；无 ATL/MFC（不需要） |
| Windows SDK | 已确认 | 10.0.19041.0 | |
| VS 内置 LLVM | 已确认 | `VC\Tools\Llvm` 存在 | clang-cl 备选，版本未测 |
| CMake | 已确认 | PATH：`3.20.0-rc1`；VS 内置 `3.20.21032501`；NDK 内置 3.22.1 | rc 版在 PATH 上不理想，功能可用 |
| Ninja | 已确认（非 PATH） | VS 内置 `Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` | 用 VS generator 可不用 Ninja |
| Git | 已确认 | 2.47.1.windows.1；本仓 local 身份 = Vin535LFJ noreply | 全局仍为公司邮箱（用户有意保留） |
| Cygwin GCC | 已确认 | `C:\cygwin64\bin\gcc.exe`/`g++` 在 PATH | ABI 不兼容 NDK/MSVC，**不可用**；注意 CMake 误选 |
| Android SDK | 已确认 | `E:\AndroidSdk`（platforms 14–35，build-tools 28–36.1） | `ANDROID_HOME` 未设；另有 `%LOCALAPPDATA%\Android\Sdk` 副本 |
| Android NDK | 已确认 | 21.4 / 22.1 / 25.1 / 27.0 | 推荐 27.0（LTS） |
| JDK | 已确认 | PATH java 17.0.7；`JAVA_HOME` = corretto-11（值带引号）；`D:\Program Files\Java\jdk-17` 存在 | Gradle 构建需会话级 `JAVA_HOME` 指向 jdk-17（PAE 已验证的做法） |
| Android Studio | 已确认 | AI-243.21565 | |
| Gradle | 已确认（无全局） | wrapper dists 缓存 4.2.1 → 9.2.0 | 用 wrapper |
| adb / 真机 | 已确认 | adb 36.0.0；`nunai_max` 在线：Android 8.1 / API 27 / arm64 / Mali-T860 GLES 3.2 / 1920×1080 / 2 GB RAM | P1 不需要；P4 最低档候选 |
| Python | 已确认 | 3.12 | 仅离线工具 |
| Desktop GLES 预览条件 | **部分具备** | 编译链完整；缺 ANGLE 二进制；无窗口库 | 见 §4.2 |
| 工作区结构 | 已确认 | 仅 `AGENTS.md`、`README.md`、`.gitignore`、`THIRD_PARTY_NOTICES_TEMPLATE.md`、`docs/`（00–11 + prompts + research）、`assets/reference-images/`（1 PNG）、`assets/benchmark-specs/`（2 JSON） | `src/ tools/ tests/ third_party/ build/` 均不存在 |
| Git 状态 | 已确认 | `master`，0 提交，无远端，全部 untracked | 身份已修正 |

### 环境缺口

1. **ANGLE 缺失**——Desktop GLES 唯一硬缺口，需安装（vcpkg `angle` 或预编译包）。
2. ~~Git 身份错误~~——已修。
3. `ANDROID_HOME` 未设、`JAVA_HOME` 指 JDK 11——P1 不受影响，P4 前处理。
4. PATH 上 CMake 是 rc1、Ninja 不在 PATH——VS generator / vcvars 可绕过。
5. Cygwin gcc 在 PATH——CMake 显式指定 generator，避免误选。

---

## 4. 技术选型审计

### 4.1 C++17 作为核心运行时 — 建议维持

- 依据 **[已验证]**：MSVC 14.29、NDK 25/27 Clang 均完整支持 C++17；C++17 是两侧最低共同线。
- 风险 **[判断]**：放弃 fastgltf 新版；C++20 库需升 VS 2022。
- 结论：`std::optional / variant / filesystem / 结构化绑定` 够用，不升工具链。

### 4.2 Desktop 与 Android 共享渲染代码 / Shader 语义 — 可行，必须用 ANGLE

- 依据 **[已验证]**：Windows 无原生 EGL/GLES（本机实测）；ANGLE 把 GLES 3.0 翻译到 D3D11（Windows 完整支持），Chrome/Edge 内置同套；ballistica 项目文档证实"Windows 走与移动端同一 GLES 代码路径"是成熟做法。

| 方案 | Shader 与 Android 共用度 | 成本 | 风险 |
|---|---|---|---|
| **A. ANGLE (D3D11) + Win32 + EGL 直连**（推荐） | 100%（同一份 `#version 300 es`） | 中：vcpkg `angle` 或自建（Chromium 构建系统，重） | 二进制体积数十 MB；双 GPU 需显式选适配器；vcpkg 依赖偶变（ballistica 记录过 zlib dll 改名事故） |
| B. 原生 WGL + 桌面 GL 4.x | 0%（两套 shader 变体） | 低 | 违反 `02:123`"不另写一套渲染实现" |
| C. SDL + ANGLE（备选） | 100%（SDL 仅窗口层） | 中 +1 依赖 | 多一层；Win32 样板拖慢 Spike 时切换 |

- **验证方法（S0-03）**：≈200 行程序 `eglGetDisplay → eglInitialize → ES3 context → Win32 surface → 画 PBR 球 → 读回 PNG`，打印 `GL_VERSION/GL_RENDERER/GL_VENDOR`；同一份 shader 源在 nunai_max 上 `glCompileShader` 成功。
- 不推荐：ANGLE Vulkan 后端。

### 4.3 GLB/glTF 2.0 作为统一交换格式 — 建议维持

- 依据 **[判断]**：Khronos 标准，Blender/Maya/Unity/Unreal 全部导出；MHR 经 Blender 可转 GLB；skin/morph/animation/PBR 材质全在核心规范。
- 风险：外部角色常用 `KHR_materials_*`、Draco/meshopt、basisu——P1 需"明确报告不支持"，不得静默。
- 验证：Khronos glTF-Sample-Assets（仓库级 CC-BY-4.0，**每个模型目录有独立许可** [已验证]）。

### 4.4 glTF 读取库选型 — 建议 cgltf 首选，fastgltf v0.9.x 备选

| 维度 | cgltf **[已验证]** | fastgltf **[已验证]** |
|---|---|---|
| 语言/标准 | C99 单头文件，零依赖 | C++20 主线；C++17 仅 v0.9.x 冻结线 |
| 许可 | MIT | MIT（+ simdjson） |
| skin / morph / animation | 核心支持；`extras.targetNames` 1.4 起 | 支持 |
| 材质扩展 | clearcoat/sheen/transmission/volume/ior/specular/anisotropy/unlit/variants/emissive_strength 全部解析 | "大量扩展"，细节需实测 |
| 嵌入纹理 | 不自动读 image；`cgltf_load_buffers` 读 buffer | 不解码图像 |
| 稀疏 accessor | 部分 | 完整 |
| 维护 | 2025-12 仍有提交；bgfx/Filament/raylib/gltfpack 在用 | 活跃；CI 测 VS2022 |
| MSVC 2019 / NDK | 无风险 | v0.9 线未在 VS2019 验证 **[假设]** |
| 速度 | 慢（JSMN） | 快 5–20× |

- P1 阶段解析速度不是瓶颈；cgltf 零依赖、与工具链零冲突。
- **验证方法（S0-02）**：Khronos 样例 `Box`、`FlightHelmet`、`CesiumMan`、`SimpleMorph`、`ToyCar`、`SheenChair` 各解析一遍，输出 feature matrix（能否解析 / 字段非空 / 耗时），两库对比。

### 4.5 写实 / 风格化共享资产管线 — 可行 **[判断]**

- 共享：网格/骨骼/蒙皮/Morph/动画/相机/场景（glTF 核心承载）。
- 分离：材质模型、灯光、色调映射（`.avpkg` 的 `styleFamily` + `AppearanceProfile`）。
- 风险：卡通资产常带 `KHR_materials_unlit` 或 MToon 类自定义 shader 期望；写实资产带 SSS/thickness 自定义数据。两者都要"扩展读取 + 显式降级"。
- 验证：P1 用写实类 `FlightHelmet`/`DamagedHelmet` 与风格化类（Kenney CC0 低模或 `BoomBox`）走同一导入路径。

### 4.6 方案遗漏/矛盾

见 §2.2 G1/G2/G5/G6。均为 P0 可补的约定，不动核心架构。

---

## 5. PAE 经验复用清单

### 5.1 建议复用（思想/测试/流程，不复制文件）

| 项 | 来源 | 复用方式 |
|---|---|---|
| 语义骨骼 ID 与 GPU palette index 分离 | PAE Rig V2 | `SemanticSkeleton` 设计原则 |
| Shape 改变后强制重验 joints/weights 的缓存失效 | PAE CharacterInstance Contract | P3 缓存 key 规范 |
| Bind pose identity / 确定性 / 左右对称测试 | PAE tests | P1 骨骼验收模板 |
| 固定相机 before/after + 设备性能日志 + 真机证据 | PAE VR-1B 报告 | `06_VISUAL_BENCHMARKS` 已吸收 |
| Android GL 线程命令队列 / EGL 生命周期 | `native/renderer/RenderThread.cpp`、`EglContextManager.cpp` | P4 读后重写 |
| stb_image 贴图解码 + 独立 UV attribute 验证 | `native/third_party/stb_image.h`、`TextureLoader.cpp` | 从上游取 stb，不拷 PAE 副本 |
| sRGB 双重解码 / 旧 APK 误判 / 图像描述模型不可信 | PAE 会话教训 | 写进 P1 验收规则 |
| CC0 MakeHuman 皮肤贴图线索 | `07:§7` | 仅候选测试纹理，P0 重新核对 PROVENANCE 与哈希 |

### 5.2 仅供参考

- SDF/ellipsoid 人体、Shape/Measurement 正向-逆向求解思路（`procedural/shape/*`）——将来作为程序化生成器之一。
- `MeshValidator / TopologyAudit / SeamAudit` 检查项——可转化为 `.avpkg` `reports/topology`。
- ClayRenderer / ImageWriter——固定截图思路。

### 5.3 不应继承

- Mode 0/3/4/5 多路径、PAHT v3、LegacyRigV1 / BoneId 0–21 / UBO[22] / 64B vertex packing、旧 JNI ABI。
- Blinn-Phong 冒充 PBR、全脸噪声 bump、头皮壳头发、loft 薄壳衣服。
- **PAE 没有桌面 GL 上下文**（`PAE_HOST` 只编无 GL 单元测试，源码中无 GLFW/SDL/EGL 桌面代码）**[已验证]**——Desktop Viewer 无可复用代码。
- PAE 两处目录**均无 LICENSE** **[已验证]**——任何源码拷贝在法律上都是"许可未明"。

---

## 6. P0 执行计划

> 只产出报告/矩阵/清单，不写生产代码。Spike 代码放 `spike/`，`.gitignore` 标明不入生产。

| ID | 任务 | 验收标准 | 依赖 | 风险 / 失败处理 | 涉及路径 |
|---|---|---|---|---|---|
| P0-00 | Git local 身份 | noreply 生效 | — | **已完成** | `.git/config` |
| P0-01 | 环境矩阵定稿 | 本文件 §3 补齐"桌面 GL 版本"实测值 | P0-03 | — | 本文件 §3 |
| P0-02 | glTF reader 选型 | 6 样例 × 2 库 feature matrix，每格标 实测/未测；首选 + 备选 + 理由 | 样例下载（需授权） | 两库都过 → 选依赖少者；都不过 → 停，报告阻塞 | `spike/gltf_probe/`、本文件 §4.4 |
| P0-03 | Desktop GLES 上下文 Spike | `GL_VERSION` 含 "OpenGL ES 3.0"、`GL_RENDERER` 含 "ANGLE" 与 "NVIDIA"；PBR 球 PNG 非黑；同一 shader 在 nunai_max 编译成功 | ANGLE 安装授权 | 装不上 → 评估 SDL 路线；双 GPU 选错 → 记录适配器枚举 | `spike/egl_probe/`、本文件 §4.2 |
| P0-04 | 第三方资产与许可证核查 | 每个 GLB 候选：来源 URL / 许可 / SHA256 / 允许用途 / NOTICE | P0-02 | 许可不明 → 直接换候选（`09:34`） | `THIRD_PARTY_NOTICES.md`（由模板实例化）、`assets/provenance/*.json` |
| P0-05 | 定义 GLB 导入约定 | 米、+Y up、+Z forward、GLSL ES 3.00、骨骼量化验收标准 | 无 | MHR 厘米 → importer 做 unit scale 并记录 | 本文件 §4.6 |
| P0-06 | P1 任务书 | 精确文件白名单、禁止路径、测试清单 | P0-02/03 | — | 修订 `docs/prompts/03_GLTF_VIEWER_IMPLEMENTATION.md` |

---

## 7. P1 执行计划（本轮不实施）

建议目录：

```
src/runtime/            平台无关核心（Skeleton / Skinning / Morph / Animation）
src/render/             GLES 渲染（ShaderProgram / GpuMesh / Texture / Material）
src/assets/             glTF 导入（cgltf 封装）+ Inspect
src/platform/win32/     Win32 + EGL 上下文
third_party/cgltf/  stb/
apps/avatarforge_viewer/
tests/
```

| ID | 任务 | 验收标准 | 依赖 | 文件范围 | 失败处理 |
|---|---|---|---|---|---|
| P1-0 | CMake 骨架 + 空窗口 | VS2019 generator 一条命令构建；`GL_VERSION` 打印 ES 3.0 | P0-03 | `CMakeLists.txt`、`src/platform/win32/*`、`apps/.../main.cpp` | 修 generator/路径，不动架构 |
| P1-1 | 静态网格显示 | `Box`/`FlightHelmet` 三角形数与 accessor 一致；朝向与 Khronos Sample Viewer 三面一致 | P1-0, P0-02 | `src/assets/{GltfLoader,Mesh}*`、`src/render/{ShaderProgram,GpuMesh}*` | 法线反向 → `glFrontFace`/winding；坐标反向 → 查 P0-05 约定 |
| P1-2 | 材质与纹理 | 0.5 灰阶贴图 → 像素 ≈ 0.5（±2/255）；normal map 开关有可见差异；metallicRoughness 通道正确 | P1-1 | `src/render/{Texture,Material}*`、`shaders/pbr.frag` | 过亮/过暗 → 查 sRGB 双重解码 |
| P1-3 | 骨骼蒙皮角色 | `CesiumMan`/`SimpleSkin` bind pose 偏差 < 1e-4；权重和 ∈ [0.999,1.001]；palette ≥ 64；骨骼可视化 toggle | P1-1 | `src/assets/Skin*`、`src/runtime/{Skeleton,Skinning}*`、`src/render/SkinnedGpuMesh*` | bind pose 不一致 → 停（S1-02）；核对 inverse bind 顺序 |
| P1-4 | Morph Target | `SimpleMorph`/`Face`：权重 0/1 像素 diff 显著；权重 0 与 base diff = 0；`targetNames` 正确 | P1-1 | `src/runtime/MorphSet*` + shader | 名称丢失 → 回 P0-02 换库 |
| P1-5 | 动画播放 | `CesiumMan` clip 循环；固定 t 两次运行截图 pixel-identical | P1-3 | `src/runtime/Animation*` | 跳变 → sampler interpolation / 时间归一化 |
| P1-6 | 固定机位截图 | `--capture` 输出 5 视角 PNG + `capture_meta.json`（相机/GL 版本/资产 SHA256/Git SHA） | P1-1..5 | `apps/.../capture*`、`tests/` | 黑帧 → 非黑帧轮询 |
| P1-7 | 测试与 inspect | CTest ≥ 6 项；`--inspect` 输出 JSON（计数 + 不支持扩展列表） | P1-1..6 | `tests/*`、`src/assets/Inspect*` | — |

P1 Gate 对照 `04:31`：无丢失纹理（P1-2）、错法线（P1-1）、反向坐标（P1-1）、错骨骼（P1-3）；来源可追踪（P0-04）；可重复启动（P1-6）。

明确不在 P1：`.avpkg` 打包器、Android 移植、IBL/SSS/阴影/头发、编辑 UI、Draco/meshopt。

---

## 8. 需要用户确认的决策

| # | 决策 | 选项 | 建议 |
|---|---|---|---|
| D1 | glTF reader 与 C++17（C1） | a) cgltf 首选 + fastgltf v0.9.x 备选；b) DEC-002 升 C++20 + VS 2022 用 fastgltf 新版 | **a** |
| D2 | ANGLE 安装授权 | 允许 vcpkg 安装 `angle` 或下载预编译包到本机 | 允许（唯一硬缺口） |
| D3 | Khronos 样例下载授权 | 允许下载约 6 个 glTF-Sample-Assets 模型（CC-BY-4.0 / 各自 CC0）作测试资产 | 允许 |
| D4 | 工作目录（C6） | a) 留在 `E:\AI-Tools\AvatarForge_Starter_Pack` 继续；b) 迁到 `E:\AI-Projects\AvatarForge` | a（避免再迁移） |
| D5 | Sprint 口径（C3） | 以 `11_FIRST_SPRINT` 为准 | 默认采纳，不同意请指出 |

Git 身份（C4）已按指示完成，不再列为决策。

---

## 9. 下一步建议

1. 用户对 D1–D5 给出裁决。
2. 执行 P0-03（ANGLE Spike）→ P0-02（reader 矩阵）→ P0-04/05，结果回填本文件，**不写任何 `src/` 代码**。
3. P0 结果经用户审核后，再授权 P1-0。
