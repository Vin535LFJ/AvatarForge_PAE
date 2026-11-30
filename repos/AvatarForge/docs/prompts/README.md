# 提示词文档索引

所有提示词默认针对 AvatarForge 新项目。把本目录与项目根目录一起交给 AI IDE / Agent 使用。

## 使用顺序

1. [`00_PROJECT_CONTEXT_AND_RULES.md`](00_PROJECT_CONTEXT_AND_RULES.md)：每次新会话先加载。
2. [`01_ARCHITECTURE_REVIEW.md`](01_ARCHITECTURE_REVIEW.md)：只读架构审查和技术决策。
3. [`02_ASSET_MODEL_RESEARCH.md`](02_ASSET_MODEL_RESEARCH.md)：对成熟人体模型/图像转 3D 模型做证据核验。
4. [`03_GLTF_VIEWER_IMPLEMENTATION.md`](03_GLTF_VIEWER_IMPLEMENTATION.md)：P1 实施提示词。
5. [`04_REALISTIC_RENDERING.md`](04_REALISTIC_RENDERING.md)：写实渲染垂直切片。
6. [`05_CUTE_STYLIZED_RENDERING.md`](05_CUTE_STYLIZED_RENDERING.md)：可爱风格化垂直切片。
7. [`06_IMAGE_TO_3D_EVALUATION.md`](06_IMAGE_TO_3D_EVALUATION.md)：图像转 3D 离线实验。
8. [`07_CODE_REVIEW_AND_RETRO.md`](07_CODE_REVIEW_AND_RETRO.md)：独立审查与复盘。

## 通用使用规则

- 一次只授权一个阶段/一个垂直切片，不要让 Agent 一次完成全部路线。
- 默认只读；只有用户明确说“实施 P1 / 修改指定文件”才允许改代码。
- 不自动 commit / push，不覆盖未提交更改，不扩展文件白名单。
- 每次实施需有测试、运行截图、性能数据、变更清单和剩余风险。
- 禁止用新架构文档替代视觉结果；遇到不确定点先做小 Spike 并给出证据。
10. [`08_FIRST_SPRINT_AUDIT.md`](08_FIRST_SPRINT_AUDIT.md)：新项目 P0/P1 前置侦察和最小 Spike。
11. [`09_CHARACTER_CREATION_PROMPTS.md`](09_CHARACTER_CREATION_PROMPTS.md)：写实/可爱角色设计、CharacterSpec 生成和图像生成提示词。
