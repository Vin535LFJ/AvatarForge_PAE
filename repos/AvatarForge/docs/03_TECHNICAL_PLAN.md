# 03 — 技术方案与工程选型

## 1. 技术基线

| 层 | 建议基线 | 备注 |
|---|---|---|
| Runtime | C++17 | 继承 PAE 已验证的跨平台工程经验，但新接口重新设计 |
| Android | NDK + GLES 3.x | 从可运行的最小角色开始，按设备能力分级 |
| Desktop | C++17 + GLES-compatible context | 共享 Runtime/Shader 语义；ANGLE/EGL/窗口库通过 Spike 选型 |
| Asset interchange | glTF 2.0 / GLB | 首选外部交换格式，不承诺所有扩展均支持 |
| Internal asset | versioned `.avpkg` | manifest、mesh、rig、morph、material、provenance |
| Asset tools | 可选 Blender / Python / C++ CLI | 仅离线工作流，不是运行时前置条件 |
| AI pipeline | Python + PyTorch/CUDA as external workers | 大模型离线/服务端，不进 Android |
| Build | CMake + Android Gradle/NDK | 逐步确定依赖，避免首轮过度搭建 |
| Tests | CTest + deterministic asset tests + golden renders | 自动结果与视觉验收并存 |

## 2. 角色资产导入

先实现 GLB 最小兼容 Profile：
- Scene / Node / Mesh / Primitive / Accessor / Buffer / BufferView；
- Position、Normal、Tangent、TexCoord 0/1、Color；
- Indices、materials、textures、samplers；
- Skin / inverse bind matrices / JOINTS / WEIGHTS；
- Animation channels and samplers；
- Morph targets: POSITION / NORMAL，支持目标命名扩展 `mesh.extras.targetNames`；
- PBR Metallic-Roughness 基础材质。

需要读取并记录但初版可以降级/警告的扩展：`KHR_materials_clearcoat`、`KHR_materials_sheen`、`KHR_materials_transmission`、`KHR_materials_volume`、`KHR_materials_ior`、`KHR_materials_specular`、`KHR_texture_basisu`、`KHR_draco_mesh_compression` 等。渲染器不支持时必须输出明确报告，不得静默丢失关键外观。

Importer 依赖选择流程：先对 `cgltf`、`fastgltf` 或其他成熟 C++ glTF reader 做 feature matrix；依据 C++17 兼容、license、morph/skin/extension 支持、embedded texture、维护状态和移动端依赖确定，不应仅凭库名预先定案。

## 3. Rig / Skinning / Facial Animation

- Rig semantic ID 与 GPU palette index 分离；源模型 bone name 到内部语义骨骼用显式 mapping profile。
- 基础 Skinning 支持 4 influences，架构允许按设备和资产 profile 扩展；Top-4 不是所有设备上的永久硬约束。
- 比较 LBS、Dual Quaternion Skinning（DQS）与 pose corrective。通过肩、腋窝、肘、膝、手指等固定动作测试决定使用范围；不能仅因为 DQS 新就默认更好。
- 面部优先使用高质量 Morph Targets / Blendshapes，骨骼辅助眼球、下颌、视线与少量辅助变形。
- 需要把 source morph 名称映射到统一语义（blink_L/R、jawOpen、smile_L/R、browRaise 等）。MHR 的 72 个面部表情是很有价值的参考，但不是要求所有资产必须完全同名。
- 形态修改后重新验证 joint / weights / morph topology compatibility；缓存 key 包含 mesh hash、shape profile hash、rig version、weight version、morph version。

## 4. 写实渲染 Profile

基础阶段：
1. 线性空间正确、sRGB 纹理解码一次、HDR pipeline 与 tone mapping；
2. GGX microfacet BRDF、Fresnel-Schlick、energy conservation；
3. IBL：irradiance/diffuse + prefiltered specular environment + BRDF LUT；
4. Albedo、Tangent-space Normal、Roughness、Metallic、AO；
5. 阴影（先稳定 shadow map，再研究 PCF/PCSS 或更高级方案）；
6. 皮肤：区域化 roughness、微法线/烘焙 pore detail、近似 SSS / screen-space diffusion；
7. 眼睛：sclera、iris、cornea、wetline/tearline、角膜高光；
8. 头发：发束/卡片材质、方向性高光（可用近似 anisotropy）；
9. 服装：fabric roughness、织物法线和 sheen；
10. 视觉质量和性能 profile 分开配置。

**禁止将简化 Blinn-Phong 加暖色 wrap light 称为完整 PBR/真实 SSS。** 命名必须与实际模型一致。

## 5. 可爱风格化渲染 Profile

- Shape language 是首要：头、脸、眼睛、鼻嘴、耳朵、手脚和头发造型均按风格设计。
- 材质采用简化 PBR 或 stylized BRDF；控制柔和高光、色彩层次和轮廓光。
- Toon ramp / stepped diffuse 作为可选风格组件，不必所有材质都做硬分段。
- 眼睛是独立的表现系统：虹膜层次、角膜高光、卡通眼神和眼睑轮廓。
- Hair clumps / cards / curves 转换为设备可控表示；不使用简单头皮膨胀壳作为正式发型。
- 统一色彩管理，控制皮肤、布料、发丝和金属道具的高光差异。

## 6. 材质数据与离线烘焙

标准材质通道：
- `baseColor`（sRGB）；
- `normal`（linear tangent-space）；
- `metallicRoughness`（linear，遵循 glTF 通道约定）；
- `occlusion`（linear）；
- `emissive`（sRGB/线性转换按规范）；
- 可扩展 `thickness` / `subsurfaceMask` / `microNormal` / `detailMask` / `specular`。

纹理分辨率不能只固定 2048。根据近景像素密度、UV 占用、目标设备显存和 mipmap 测量 1K/2K/4K。将离线高质量纹理转换为 ASTC/ETC2 等设备适配格式的方案纳入后续性能阶段。

AI/神经反演可以辅助生成 Albedo、Normal、Roughness、Displacement 和区域 Mask，但必须验证：UV 对齐、色彩空间、通道含义、接缝、视角依赖和在不同灯光下是否稳定。AI 生成的材质不能只在一张参考照片灯光下看起来正确。

## 7. 图像到角色生成技术

### 真人图像
- 单图：先用参数化人体拟合（MHR 类）建立可控基体，再用单图 3D 模型补充衣服、头发、附件和材质；对遮挡背面标记低置信度。
- 多图/视频：人体/人脸重建、相机估计、多视角一致性、纹理融合；可研究 ECON/DECA/其他方法。
- 生成后必须经过拓扑、UV、法线、mesh manifold、眼口结构、Rig、权重、表情和动作 QA。

### 卡通图像
- 用通用 image-to-3D 候选生成初始形体与贴图；
- 按角色风格重构比例与面部；
- 对关键关节/脸部做可动画拓扑；
- 自动 Rig 后必须人工/半自动校正；
- 形成 style-specific shape controls 和 shader profile。

生成模型产出的 dense/arbitrary topology 不应直接等于 runtime topology。需要 decimation/retopo、UV、normal baking、rigging 和 LOD 工序。

## 8. 资产编译工具

建议独立 CLI：`avatarforge-assetc`。

输入：GLB/GLTF + source metadata + optional rig map/profile。  
输出：`.avpkg` + 验证报告 + 标准相机截图。

阶段性命令示例（设计建议，尚未实现）：
```bash
avatarforge-assetc inspect character.glb
avatarforge-assetc validate character.glb --profile realistic-human
avatarforge-assetc convert character.glb --out character.avpkg --profile realistic-human
avatarforge-assetc render-check character.avpkg --views front,three-quarter,side,back,face-closeup
```

## 9. 桌面与 Android 性能

先以 Desktop Viewer 验证质量，再移植到 Android。Android 性能 Gate 在目标设备、目标分辨率、目标纹理和动画下测量。

必须记录：FPS、frame time P50/P95/P99、draw calls、triangles、texture memory、CPU skinning time、GPU time、shader variants、asset load time、peak memory、thermal steady-state。不要以 PAE 旧设备的 48–55 FPS 推断新高保真角色仍能达到同样帧率。

## 10. 关键非目标

- 第一版不要求在手机上运行 TRELLIS.2 等数十亿参数模型。
- 第一版不要求所有 glTF 扩展。
- 第一版不要求自研完整数字人训练模型。
- 第一版不要求视频模型实时驱动画面。
