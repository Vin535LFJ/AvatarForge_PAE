# 02 — 最终架构目标

## 1. 架构总览

```text
┌─────────────────────────────────────────────────────────────────────┐
│                    Creation / Authoring Layer                        │
│ Text Prompt · Reference Image · Multi-view Photos · Video · Sliders  │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │
┌──────────────────────────────────▼──────────────────────────────────┐
│                Offline AI & Reconstruction Layer                     │
│ LLM → CharacterSpec | Human Parametric Fit | Image-to-3D             │
│ Face Reconstruction | Texture/Material Inference | Retopo/UV/Rig     │
│ Neural Inverse Rendering / Detail Baking (later)                     │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │ candidate assets + metadata
┌──────────────────────────────────▼──────────────────────────────────┐
│                       Asset Build Pipeline                            │
│ GLB/glTF Import → Validate → Normalize → Rig Map → Material Convert  │
│ Morph/Animation Convert → LOD → Compress → Provenance → AVPKG         │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │ versioned AvatarPackage
┌──────────────────────────────────▼──────────────────────────────────┐
│                      AvatarForge Runtime Core                        │
│ Scene · CharacterInstance · Mesh · Skeleton · Morph · Animation      │
│ Material · Resource Cache · Camera · Lighting · Render Queue         │
└──────────────────────────────────┬──────────────────────────────────┘
                                   │
                  ┌────────────────┴────────────────┐
                  │                                 │
┌─────────────────▼────────────────┐ ┌──────────────▼──────────────────┐
│ Realistic Appearance Profile     │ │ Cute Stylized Appearance Profile│
│ GGX/IBL/SSS/Skin/Eyes/Hair/Cloth │ │ Shape language/Toon/Rim/Eyes     │
│ Texture detail / shadows / AO    │ │ Soft lighting / stylized materials│
└─────────────────┬────────────────┘ └──────────────┬──────────────────┘
                  └────────────────┬────────────────┘
                                   │
┌──────────────────────────────────▼──────────────────────────────────┐
│                     Rendering Backends                               │
│ Desktop Preview (same renderer core) · Android NDK / GLES 3.x         │
└─────────────────────────────────────────────────────────────────────┘
```

## 2. 架构原则

### 2.1 几何来源多样，角色接口统一

生产角色几何可以来自：
- 参数化人体模型（如 MHR）；
- 高质量授权的现成角色资产；
- 真人图像/视频重建；
- 单图 3D 生成后再规整；
- PAE/AvatarForge 自有程序化生成器。

这些来源都不直接进入 Renderer。它们必须经过 Asset Build Pipeline，转成同一内部 `AvatarPackage`。这避免一套来源维护一条独立运行时。

### 2.2 写实与风格化分开建模、共用运行时

共用：网格、Skeleton、Skinning、Morph Targets、Animation、Camera、Scene、Resource、渲染调度与平台接口。

分开：脸部设计参数、比例系统、皮肤/眼睛/头发/服装材质配置、灯光风格和最终颜色管理。不要把同一个脸型生成器和一套 Shader 强行覆盖两种风格。

### 2.3 AI 是离线创作与增强，不是运行时渲染依赖

LLM 解析用户意图并生成 `CharacterSpec`；CV/3D 模型在离线或服务端处理照片；神经反演/生成模型输出几何、纹理、材质估计和细节；Asset Compiler 将这些结果标准化。Android Runtime 只读取轻量资产和参数。

### 2.4 资产是产品的一等公民

每个资产必须有 manifest、版本、来源、许可证、拓扑报告、材质通道、Rig 映射、Morph 名称、LOD、Hash 和截图。任何没有 provenance 的模型/贴图不得进入产品包。

## 3. 核心模块

| 模块 | 职责 | 不负责 |
|---|---|---|
| CharacterSpec | 角色风格、身份、比例、服装、头发、外观参数 | 直接生成 GPU 顶点或 Shader |
| Geometry Provider | 提供 mesh/shape target/morph/guide surface | 决定平台渲染 |
| Rig & Deformation | semantic skeleton、权重、pose correctives、morph | 锁死某个资产源骨骼命名 |
| Asset Compiler | glTF 导入、映射、校验、压缩、打包 | 在线大模型推理 |
| Avatar Runtime | 角色实例、动画、资源生命周期 | AI 图像生成 |
| Appearance Profiles | realistic / cute-stylized 材质和视觉规则 | 几何拓扑修复 |
| Render Core | PBR、风格化、灯光和后处理 | 资产生成/绑定 |
| AI Pipeline | 文本解析、图像重建、材质反演、细节烘焙 | 每帧实时绘制 |
| QA & Benchmark | 自动测试、截图、视觉和性能评估 | 以编译成功代替人眼验收 |

## 4. 内部资产格式：AvatarPackage（建议）

先以 GLB/glTF 2.0 作为外部交换格式；内部格式可设计为版本化目录或 ZIP 包，例如 `.avpkg`：

```text
character.avpkg/
├── manifest.json
├── mesh/                 # base mesh, LODs, optional meshlets
├── rig/                  # semantic skeleton, source mapping, skin weights
├── morphs/               # facial/body morph targets and names
├── animation/            # clips, retarget maps, metadata
├── materials/            # material profiles and texture references
├── textures/             # baseColor, normal, roughness, metallic, AO, etc.
├── thumbnails/           # standard camera renders
├── reports/              # topology, rig, texture, provenance, license
└── provenance/           # source URLs, author, license, hashes, conversion log
```

`manifest.json` 最少字段：`schemaVersion`、`assetId`、`displayName`、`styleFamily`、`sourceFormat`、`units`、`coordinateSystem`、`meshHash`、`rigVersion`、`materialProfileVersion`、`lods`、`morphTargetNames`、`licenseRefs`、`sourceProvenance`、`converterVersion`。

不在首轮就把所有内容塞进一个自定义二进制文件。先保证 GLB→内部结构可追踪、可测试、可回滚。

## 5. 角色数据契约

推荐的逻辑对象：
- `CharacterDefinition`: 资产模板、风格 Profile、可定制参数范围；
- `CharacterInstance`: 某次具体角色的 mesh、rig、morph、material、pose、cache；
- `CharacterSpec`: 用户意图结构化描述；
- `SemanticSkeleton`: 稳定语义骨骼 ID，与 GPU palette index 分离；
- `MorphSet`: 语义名称、目标 delta、范围、互斥/协同规则；
- `AppearanceProfile`: realistic 或 cute-stylized 及具体材质参数；
- `AssetProvenance`: 来源、许可证、Hash、变换记录。

任何 Shape 改变后，必须显式验证关节位置、蒙皮权重和 Morph 是否仍然有效。不得因顶点数一样就默认复用旧缓存。

## 6. 平台策略

- Desktop Preview 与 Android 必须使用同一个 Runtime/Renderer 核心和同一套 Shader 语义；桌面可以使用更高质量配置，但不另写一套完全不同的渲染实现。
- 初期 PC 预览可用 GLES 3.x + ANGLE/EGL 等方式构建一致的着色器环境；最终选择需要做小规模技术试验，不在本文件先锁定某个窗口库。
- Android 使用 NDK + GLES 3.x；设备能力检测、纹理压缩、骨骼 palette、morph、阴影和渲染分辨率必须基于真实设备测量。
- 高级离线模型使用 Python/PyTorch/CUDA 单独运行；不得把 Python/PyTorch 依赖带进 Android Runtime。
