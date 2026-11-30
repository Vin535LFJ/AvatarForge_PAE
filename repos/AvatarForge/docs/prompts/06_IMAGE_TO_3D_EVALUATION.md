# Prompt 06 — P5：单图/多图到 3D Avatar 离线评估

```text
任务：比较可用图像到 3D 的模型和人体重建方法。当前第一轮只做离线实验，不改 Runtime，不做商业集成。

评估输入：
A. 真人：经过授权的成年人物正面照片；B. 同一真人正面+45°+侧面；
C. 原创可爱风格化角色正面设计图；D. 同一角色 front/side/back 设计图。

比较候选：TRELLIS.2、Hunyuan3D 2.1、Stable Fast 3D；真人补充 MHR 参数拟合、DECA/ECON 等。版本和许可必须在当天从官方来源重核。

每个候选统一记录：
- input hash / prompt / model version / checkpoint hash；
- OS/GPU/VRAM/CUDA/PyTorch；
- inference time / peak VRAM / output size；
- generated mesh topology、组件数、边界边、非流形边、退化面；
- UV seams、texture resolution、BaseColor/Roughness/Normal/Metallic；
- front/three-quarter/side/back render；
- face close-up 和遮挡/背面幻觉；
- 是否可直接 skeleton skinning、是否有 morph targets；
- retopo、UV、rigging、blendshape 需要多少人工处理；
- 许可证、依赖、模型权重和输出使用条件。

真人单图重点：身份外观、脸部相似、衣物结构、背面猜测、头发重建、面部拓扑和可动画性。
卡通单图重点：风格保留、剪影一致、眼睛和发束、衣服结构、多视角一致性。

不要将网格生成质量等同可动画角色质量。输出模型评分、失败案例、选型结论、人工修复步骤、成本和风险。任何许可不清的候选不得进入 AvatarPackage 发行版本。
```
