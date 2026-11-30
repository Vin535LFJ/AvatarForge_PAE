# PAE Demo PBR — 皮肤贴图管线（真机验证，观感根本提升）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `34448f1`
- 任务：落地外部评审方案可行部分——PBR 渲染管线 + 给 PAHT 贴 CC0 皮肤贴图（负责人裁决）
- 状态：**IMPLEMENTED / DEVICE VERIFIED**（角色从灰 clay → 完整贴图风格化人类）
- 设备：nunai_max（Mali-T860，GLES 3.2）

## 0. 根因与方案校准

外部评审与本机诊断一致：**瓶颈是材质/渲染（无贴图/无法线/无阴影），非几何/算法**。评审 Task1「Blender/Substance 离线雕刻专业资产」**本机不可执行**（无 Blender/MakeHuman/Substance，已查）。可行替代：PAHT 自带 **MakeHuman UV**，直接贴 MakeHuman 兼容 CC0 皮肤贴图——不用雕刻/换模型。

## 1. 实现（加法，冻结契约零改动）

| 新增/修改 | 内容 |
|---|---|
| `native/third_party/stb_image.h`（新） | v2.34 public domain，PNG/JPEG 解码 |
| `renderer/gl/TextureLoader.h/.cpp`（新） | `decodeImage`：内存 PNG→RGBA8，垂直翻转匹配 MakeHuman UV（v 向上） |
| `jni_bridge.cpp`（加法） | `nativeLoadSkinAsset`：读 APK 皮肤资产→字节转发（新 JNI 入口，旧签名零改动） |
| `EngineRuntime`/`RenderThread`（加法） | `setSkinTextureBytes`/`postSkinTextureBytes`/`SetSkinTextureBytes` 命令；GL_RGBA8 上传+mipmap |
| `RenderThread` mode-5（加法） | `uploadUv`（独立 UV VAO，location 5，复用已有机制）；绑定皮肤纹理；`drawUv` |
| skinned shader（加法） | `aUv`(loc5)/`vUv`；`uSkinTex`/`uHasSkinTex`；skin 材质采样贴图；SSS 暖透光（减弱） |
| `NativeBridge.kt`/`MainActivity.kt`（加法） | `loadSkinAsset` + onCreate 加载 |
| `assets/human_template/skin_bronze.png`（新） | CC0 皮肤贴图 2048² |

**冻结契约核实零 diff**：64B 顶点格式（UV 走独立 VAO，不改 packing）、UBO[22]、旧 JNI ABI、mode-3/4。

## 2. 资产与许可

- `skin_bronze.png`：Toigo Natural Male Skin（light_skin_male_bronze），MargaretToigo，MakeHuman Community skins02，OpenGameArt 镜像，**CC0-1.0**。2048×2048，MakeHuman UV 布局，脸/手/脚岛齐全。来源/许可记入 `assets/human_template/PROVENANCE.md`。

## 3. 关键修复

- **sRGB 双重解码 bug**：初版上传 GL_SRGB8_ALPHA8（GL 自动解码）+ shader `pow(2.2)` 再解码 → 皮肤过红过饱和。改 **GL_RGBA8**（display-ready，与 uniform 管线一致）+ 直接采样 → 自然淡桃肤色。
- **脸特征**：贴图脸岛与 PAHT 头 UV 未对齐（贴图五官不显示），故保留椭球眼/眉/唇几何供五官，贴图供自然肤色。

## 4. 真机验证

- 皮肤贴图加载 `skin texture uploaded 2048x2048`；自然淡桃肤色（非红）。
- 脸有眼/眉/唇；身体皮肤贴图 + 蓝衣 + navy 裤 + 棕发。
- **贴图随变形稳固**（视频驱动/举臂帧皮肤不滑动/不撕裂）。
- 模型确认"读作完整贴图风格化人类角色，而非无贴图模型"。
- 确定性 probe：身体 UV 13380/13380 非零；衣服变形/腰部覆盖/无杂散沿用 Demo B 验证。

## 5. 已知遗留 / 下一步 PBR

- 法线贴图（皮肤毛孔微观起伏）、shadow mapping（自阴影）、AO 尚未做——当前仍偏"平滑贴图"，缺微观立体感。
- 贴图脸岛与 PAHT UV 对齐（可省椭球五官）。
- 衣服/头发贴图（当前纯色）。
-  ellipsoid 五官仍偏粗糙。

## 6. 证据

`evidence/demo-pbr/images/`：before-clay-body.png（灰 clay 对照）、after-textured-body.png、after-textured-face.png、after-textured-video.png、after-textured-arms.png。