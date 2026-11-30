# Prompt 02｜AvatarForge CharacterSpec 与离线 Asset Compiler

**使用条件：** F1 已证明新增角色资产能够进入 PAE Runtime；用户另行授权本轮。此任务可先做接口 Spike，再实现小范围功能。

## 产品目标

让用户通过可理解的语义参数创建/编辑角色；底层可使用 MakeHuman Targets、可许可的外部网格、程序化局部几何或 AI 输出，但所有数据进入统一的来源登记、参数求解、编译、验证和 PAE 预览流程。

不要要求用户手工在 Blender/Maya 创建每一个角色；允许 DCC 作为可选离线检查、UV 修复、烘焙和转换工具，但不是产品的强制使用条件或运行时依赖。

## 第一阶段限制

只实现已审计、已验证的 3–5 个参数。不要一开始实现所有面部、身体、发型、服装参数。

首先审计 PAE 当前可用 Target、Morph、测量和编译器，识别空 Target、未接线字段和非线性响应。尤其不能将空的 `universal-male-young-averagemuscle-averageweight.target` 当成已工作的年龄/肌肉/体重参数。

## CharacterSpec 最小模型

设计可版本化 schema，至少包括：
- character_id / schema_version / seed;
- style_profile: realistic_human_v1 / stylized_original_v1;
- base_template_id / base_template_version;
- proportion: stature, head_body_ratio, shoulder, waist, hip;
- body_shape: 已验证可控的少量语义参数;
- face: 初期只登记已经有实际实现的参数;
- appearance: skin/hair/eye/garment style refs;
- rig_profile / material_profile;
- provenance / validation summary.

字段命名不得暗示没有实现的能力。`supported=false`、状态枚举或 schema capability registry 必须能表达未支持。

## Parameter Catalog

每个参数必须包含：
- semantic_id、display_name、unit、range、default;
- Target/Morph IDs 与权重函数；
- source revision/hash 与许可；
- affected regions / non-target influence;
- response curve、是否非线性/非加性；
- measurement protocol；
- symmetry policy；
- min/max / out-of-range fallback；
- test IDs 和生成结果 SHA。

统计同时给出 whole-region mean、affected-only mean、coverage、p95；不可混淆。

## Offline Asset Compiler

- 输入源资产与 provenance manifest；
- 执行许可 Gate；
- 解析并规范化单位/轴向/法线/UV/材料/拓扑；
- 应用高层参数到 Target/Morph；
- 生成 PAE 兼容 template/package；
- 写出 deterministic hash、compiler version、日志；
- 输出可读 manifest 和机器可验证报告。

先与现有 `.paht v3`/F1 manifest 兼容，不要未经证明再设计一个完全独立的大型二进制容器。

## 验收

1. 相同输入 + 相同 seed + 相同 compiler 生成确定结果；
2. 每个支持参数单独改变时，网格确实按预期改变；
3. 每个参数都有测量和影响区域，不存在“JSON 改了但 Mesh 不动”；
4. `0` 参数恢复基线，参数顺序不改变结果（容许明确记录的浮点误差）；
5. 组合参数需检查非加性和副作用；
6. 输出包被 PAE Runtime 加载，并生成本轮新截图；
7. 旧资产兼容回归；
8. 资产许可证和 provenance 可追溯。

本轮不做复杂 GUI。先提供 CLI/JSON/manifest 形成可自动化的最小创作闭环。不要 commit/push，等待用户验收。
