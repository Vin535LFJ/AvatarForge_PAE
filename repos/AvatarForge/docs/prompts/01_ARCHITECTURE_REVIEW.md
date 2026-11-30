# Prompt 01 — 独立架构审查（只读）

```text
请对 AvatarForge 做独立、证据驱动的架构审查。当前任务是 READ_ONLY：不得修改代码、文档、配置或资产，不得 commit/push。

先阅读：
- docs/00_START_HERE.md
- docs/01_PRODUCT_TARGET.md
- docs/02_FINAL_ARCHITECTURE.md
- docs/03_TECHNICAL_PLAN.md
- docs/04_PHASES_AND_GATES.md
- docs/05_ASSET_AND_MODEL_CANDIDATES.md
- docs/08_GOVERNANCE_AND_LICENSES.md

审查问题：
1. 架构是否能支持写实和可爱风格化两条角色表现路线，同时共享统一 Runtime？
2. GLB/glTF → Asset Compiler → AvatarPackage 的接口是否足够完整？列出缺失的数据字段和兼容性风险。
3. Rig、Skinning、Morph、Animation、LOD 的抽象是否能承载 MHR、授权商业资产和图像转 3D 输出？
4. Desktop Preview 是否能与 Android GLES 复用同一核心？指出必须做的最小技术 Spike。
5. 哪些模块应该在 P1/P2 之前禁止建设？防止过度设计。
6. 哪些 PAE 经验可复用，哪些旧约束不能带入？
7. 视觉 Gate 是否可量化、可复现、可人眼验收？
8. 第三方模型、模型权重、资产和依赖许可是否有未覆盖风险？

输出：
A. 总体结论（通过/有条件通过/不通过）；
B. 最高优先级的 5 个架构问题；
C. 最小调整建议（不得提出全面推翻路线，除非有证据证明不可行）；
D. P1 最小任务拆分；
E. 风险和 Stop Conditions；
F. 引用文件、代码路径、官方链接和检验依据。

每个结论注明“已证实事实 / 合理推断 / 待验证假设”。不要编造性能数据或模型能力。
```
