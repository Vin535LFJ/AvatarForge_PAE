# AvatarForge — 新一代可控 3D 角色生成与运行时

> 工作名：**AvatarForge**。本仓库是从零建立的新项目规划与启动资料包，不是 PAE 的分支，也没有修改 PAE。
>
> 当前版本：`0.1 / Architecture & Research Baseline`  
> 编制日期：2026-11-30  
> 首要目标：先交付两个真实可观察、可旋转、可驱动的高质量 3D 角色样板，再做图像到 3D 和神经渲染增强。

## 从哪里开始

1. 阅读 [`docs/00_START_HERE.md`](docs/00_START_HERE.md)：项目边界、核心决策和启动方式。
2. 阅读 [`docs/01_PRODUCT_TARGET.md`](docs/01_PRODUCT_TARGET.md)：写实角色和可爱风格化角色的产品目标。
3. 阅读 [`docs/02_FINAL_ARCHITECTURE.md`](docs/02_FINAL_ARCHITECTURE.md)：最终架构目标和模块边界。
4. 阅读 [`docs/03_TECHNICAL_PLAN.md`](docs/03_TECHNICAL_PLAN.md) 与 [`docs/04_PHASES_AND_GATES.md`](docs/04_PHASES_AND_GATES.md)：技术选型、阶段和验收标准。
5. 阅读 [`docs/05_ASSET_AND_MODEL_CANDIDATES.md`](docs/05_ASSET_AND_MODEL_CANDIDATES.md)：人体模型、图像转 3D 模型和许可评估。
6. 阅读 [`docs/06_VISUAL_BENCHMARKS.md`](docs/06_VISUAL_BENCHMARKS.md)：视觉目标和对照素材。
7. 阅读 [`docs/11_FIRST_SPRINT.md`](docs/11_FIRST_SPRINT.md)：第一阶段工作包。
8. 使用 [`docs/prompts/README.md`](docs/prompts/README.md) 中的提示词驱动 AI 工作流。

## 项目状态

- [x] 新项目目标和架构决策基线
- [x] PAE 经验迁移清单
- [x] 候选模型和研究资料索引
- [x] Agent 提示词模板与首个 Sprint 任务书
- [x] 视觉验收基准和原创写实人物参考图
- [ ] 资产导入器
- [ ] Desktop Viewer
- [ ] 写实角色样板
- [ ] 可爱风格化角色样板
- [ ] Android GLES3 运行时
- [ ] 图片到 3D 生成流程

**本包目前是架构/研究交付，不包含已实现的角色渲染代码或可动画 GLB 模型。** `assets/reference-images/realistic_male_01_turnaround_reference.png` 是原创 AI 生成的二维视觉目标图，不是 3D 模型、扫描数据或已绑定角色。

## 推荐的新工作目录

Windows：`E:\AI-Projects\AvatarForge`  
macOS/Linux：`~/projects/AvatarForge`

可以把本资料包解压到该目录，然后初始化新的 Git 仓库。原 `ProceduralAvatarEngine` 保持独立、只读参考；不要把新项目放进 PAE 工作树，也不要直接覆盖旧工程。

## 目录结构

```text
AvatarForge/
├── README.md
├── AGENTS.md
├── .gitignore
├── THIRD_PARTY_NOTICES_TEMPLATE.md
├── docs/
│   ├── 00_START_HERE.md
│   ├── 01_PRODUCT_TARGET.md
│   ├── 02_FINAL_ARCHITECTURE.md
│   ├── 03_TECHNICAL_PLAN.md
│   ├── 04_PHASES_AND_GATES.md
│   ├── 05_ASSET_AND_MODEL_CANDIDATES.md
│   ├── 06_VISUAL_BENCHMARKS.md
│   ├── 07_PAE_REUSE_LEDGER.md
│   ├── 08_GOVERNANCE_AND_LICENSES.md
│   ├── 09_RISKS_AND_DECISIONS.md
│   ├── 10_RESEARCH_SOURCES.md
│   ├── 11_FIRST_SPRINT.md
│   └── prompts/
├── assets/
│   ├── reference-images/
│   └── benchmark-specs/
├── src/
│   ├── runtime/
│   ├── render/
│   ├── assets/
│   └── animation/
├── tools/
│   ├── assetc/
│   └── ai_pipeline/
├── tests/
├── third_party/
└── build/
```

## 核心原则

- 视觉目标优先于保留旧实现；先有真实可见的角色，再扩展抽象架构。
- 成熟角色模型是几何、拓扑和形变知识来源；程序化系统负责可控修改，不重复造轮子。
- 写实和可爱风格化采用两套表现配置/材质模型，共享角色运行时和资产管线。
- 图像到 3D、大模型、神经渲染属于离线或服务端生成链；Android 运行时不依赖视频生成服务。
- 所有外部模型、权重、纹理、参考图必须有来源、版本、许可和使用范围记录。
- 默认只研究和规划；任何生产代码修改必须明确授权、限定文件白名单并提供测试及可见证据。
