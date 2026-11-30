# 05 — 资产与模型候选研究表

> 本文是研究 shortlist，不是集成授权。许可必须在实际下载的代码、权重、资产和依赖上逐项核对。模型代码许可不自动覆盖训练数据、生成输出、第三方依赖或下载的角色资产。

## 1. 参数化/可动画人体模型

| 候选 | 主要用途 | 优势 | 不足/注意 | 当前建议 |
|---|---|---|---|---|
| [MHR](https://github.com/facebookresearch/MHR) | 全身形状、Rig、姿态修正、面部表情研究 | Apache-2.0；45 identity、204 pose、72 expression 参数、7 LOD；有 FBX/Rig 资产 | 不是带有完整影视级皮肤/头发/服装的最终角色；其 Python/PyTorch 是离线研究路线 | **第一优先级几何/Rig参考** |
| [SMPL-X](https://smpl-x.is.tue.mpg.de/) | 身体+手+脸参数化研究 | 学术界广泛使用；人体统一模型 | 需遵守官网模型使用协议；不把研究许可推断为商业分发许可 | 研究参考，许可审查后再用 |
| [DECA](https://deca.is.tue.mpg.de/) | 单图/视频人脸形状和细节估计 | 身份/表情/细节分层思路值得研究 | 检查代码、模型权重、数据、商业使用许可和当前兼容性 | 离线面部研究 |
| [ECON](https://econ.is.tue.mpg.de/) | 穿衣人体单图重建 | 可用于研究 clothed-human reconstruction | 与人体模型、SMPL-X 等依赖有许可关联；不是可直接运行的完整角色生产线 | 真人图像方向研究候选 |
| [MetaHuman](https://www.metahuman.com/) | 高保真角色外观/生产流程参考 | 角色资产、皮肤、头发、Rig、动画生产质量高 | Epic 许可、导出、引擎外使用和分发限制必须单独确认；不能默认可把资产打包进 AvatarForge | 视觉/工艺基准，不作为首轮依赖 |

## 2. 单图 3D 生成候选

| 候选 | 主要用途 | 已知特点 | 风险 | 建议 |
|---|---|---|---|---|
| [TRELLIS.2](https://github.com/microsoft/TRELLIS.2) | 单图到高细节网格/PBR 资产 | 官方仓库描述 4B 模型、O-Voxel、复杂拓扑和 BaseColor/Roughness/Metallic/Opacity；代码与模型标注 MIT | 当前 README 提示 Linux、CUDA，至少 24GB NVIDIA GPU；不是人体 Rig/表情系统，输出仍需角色后处理；第三方依赖许可需检查 | **P5 第一候选** |
| [Hunyuan3D 2.1](https://github.com/Tencent-Hunyuan/Hunyuan3D-2.1) | 图像到几何和 PBR 纹理 | 形状与材质分离，可做高质量单图资产生成 | 使用 Tencent Hunyuan 3D 2.1 Community License，另含第三方依赖条款；区域/分发/用途有约束 | 许可合规后作对照 |
| [Stable Fast 3D](https://github.com/Stability-AI/stable-fast-3d) | 快速单图网格重建/UV/材质 | 关注 UV unwrapping、mesh artifacts 和快速 feed-forward reconstruction | Stability AI Community License；收入门槛等条款要审阅，依赖也有各自许可 | 快速 baseline |
| [Tripo](https://www.tripo3d.ai/) | 托管式 image/text-to-3D 服务 | 可以作为服务型输出与质量比较 | API 条款、存储、训练使用、输出权利和成本须审查 | 可作为外部对照，不设 Runtime 依赖 |

## 3. 为什么 TRELLIS.2 不是“单图直接生成完整数字人”的终点

TRELLIS.2 强在从单图生成复杂 3D 资产和材质，不等于它天然提供：
- 符合人类面部动画的边缘流拓扑；
- 眼睑/口腔/牙齿等正确分层结构；
- 语义骨骼、可复用权重和姿态修正；
- 72 个或同等语义的面部表情；
- 服装与身体在动态中的稳定分离；
- 适合实时渲染的 LOD 和 GPU 预算。

因此，TRELLIS.2 的输出首先是 **3D 资产候选**，而不是自动被视为 AvatarPackage。

## 4. 图像生成真人的组合路线

推荐不是只押一个模型，而是按职责组合：
1. MHR 类参数化人体拟合提供可控 body/rig/pose 基础；
2. DECA/其他 face reconstruction 估计身份相关人脸形态/细节；
3. TRELLIS.2/Hunyuan3D 等用于头发、衣服、鞋、配件或整图形状生成对照；
4. 离线处理做 retopology、UV、texture baking、rig transfer、morph mapping；
5. PAE/AvatarForge 只消费标准化 AvatarPackage。

这条组合路线必须通过实验验证，不预先承诺单图即可无人工修整地生成生产级数字人。

## 5. 图像生成卡通角色的路线

- 输入最好使用角色设计图：正面、侧面、背面或 3/4 图；
- 通用单图模型先生成初始 3D 体块和颜色；
- 风格适配环节调整脸型、眼睛、比例、发束、服装和轮廓；
- 关键脸部、肩肘髋膝、手指位置建立更适合动画的拓扑；
- 通过 semantic rig mapping 和动作测试再进入生产包。

## 6. 第一轮模型对照数据集

至少准备 4 组输入：
- R-HUM-01：成年东亚男性正面中性照片（本人/授权模特/合规合成图）；
- R-HUM-02：同一人的正面+侧面+45°（多视角对照）；
- CUTE-01：原创可爱风格化全身人物单视图；
- CUTE-02：同一角色 front/side/back 设计图。

不要使用未经授权的个人照片，不要把电影角色截图作为商业训练输入。每个输入文件都要记录 consent/source/license。

## 7. 选择模型的评分权重

- 视觉形状和身份相似度：25%；
- 拓扑/可重拓扑成本：20%；
- UV/材质质量：15%；
- Rig/动画后处理成本：15%；
- 生成时间和 GPU 显存：10%；
- 稳定性/可复现：5%；
- 许可证/可分发性：10%（许可是硬性否决项，不可用高分抵消）。
