# Prompt F2｜AvatarForge Asset Catalog 与 CharacterSpec 最小闭环

**前置条件：** F1 G1 已通过，或负责人明确批准在 F1 未完全通过时只做无依赖的设计工作。

## 目标

在 AvatarForge 建立最小可用生产数据层，让一个角色项目能引用受许可约束的源资产，表达角色语义参数，并调用 PAE Offline Core 生成可追溯运行时产物。不要先做全功能 UI。

## 先审计

- AvatarForge 当前语言、模块、存储方式、CLI/UI 结构和现有角色/资产数据模型；
- Starter Pack 中 CharacterDefinition/ShapeModel 等契约哪些是真实代码、哪些仅是声明；
- PAE 当前可调用的 Host compiler/tool、参数、产物和日志；
- F1 最终采用的资源格式和接口；
- 已有文件不能覆盖，未提交 WIP 不能丢失。

## 最小交付

1. Asset Catalog：稳定 ID、资源类型、来源、revision、SHA-256、license 状态。
2. CharacterSpec v1：character type、StyleProfile、base topology、parameters、source refs、build options。
3. Parameter Catalog：unit/range/default/status/backend mapping/validation。
4. Build Orchestrator：通过 PAE 已有 CLI/API 调用编译；记录输入、输出、工具版本、退出码、warning/error。
5. Build Report：资源计数/格式版本/hash/复现信息。
6. 一个最小可重复角色样本，不先做复杂批量生产 UI。

## 约束

- AvatarForge 不复制 PAE 的 mesh/PAHT/Morph/Rig/Weights 算法。
- 不在 AvatarForge 内新建核心 Renderer。
- CharacterSpec 不含 PAE 顶点索引或 GPU Buffer 布局。
- 不得将没有后端实际映射的参数标成 SUPPORTED。
- 未确认许可资产不得进入编译或发布路径。
- 不自行发明新的 Runtime 文件格式；以 F1 验证后的 PAE 入口为准。

## 工作方式

先只读设计，输出精确文件白名单和迁移方案，等待批准后实现。实现后要求同输入同工具版本重复构建比对、无效参数测试、损坏资产/错误许可状态测试。结束后停止。
