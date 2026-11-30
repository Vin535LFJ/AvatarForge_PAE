# Prompt 02 — 数字人体/角色资产与模型研究

```text
任务：对 AvatarForge 的成熟角色资产与模型候选进行最新、全面、可复核的研究。当前为 READ_ONLY，不下载未经许可的资产、不集成、不修改项目文件。

候选类别：
- 参数化人体：MHR、SMPL-X，以及有明确许可的替代方案；
- 面部：DECA 和当前可用的人脸重建方案；
- 高保真角色工艺参考：MetaHuman 等；
- 图像到 3D：TRELLIS.2、Hunyuan3D、Stable Fast 3D、Tripo 等；
- 可爱风格化角色：原创或明确可用于研究/商业的完整 3D 资产。

每个候选都必须检查：
1. 项目主页、论文、官方仓库、最新 commit/release；
2. 代码 license、权重 license、模型资产 license、训练数据声明、第三方依赖 license；
3. 输入输出：是否是 mesh、UV、PBR maps、skeleton、skin weights、blendshapes、animation；
4. 网格拓扑是否适合人脸近景和动画；
5. 是否需要 retopology、UV、rig transfer、morph conversion；
6. 硬件要求、操作系统、推理时间（注明官方测试硬件）；
7. 是否可离线使用，是否必须调用云 API；
8. 商业分发、衍生模型、生成结果和用户内容限制；
9. 对 AvatarForge 的适合程度和最小验证步骤。

输出矩阵至少包含：
- Best geometry/Rig reference；
- Best single-image 3D baseline；
- Best clothed-human reconstruction candidate；
- Best stylized character sample source；
- Lowest integration-risk fallback。

最后选择不超过 2 个首轮 POC 候选。许可证未明确者必须标为“研究候选/禁止打包”，不能以星级或技术效果覆盖许可风险。
```
