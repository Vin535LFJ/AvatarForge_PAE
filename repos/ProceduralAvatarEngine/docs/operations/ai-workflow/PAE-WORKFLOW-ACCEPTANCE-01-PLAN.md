# PAE-WORKFLOW-ACCEPTANCE-01 — 父级计划

- 任务 ID：PAE-WORKFLOW-ACCEPTANCE-01
- 日期：2026-11-29
- 分支：`poc-sm/shape-model-v2` · 基线 HEAD `c7acdc3`（本地=远端，实测）
- 主工作流：`workflows/engineering-round-workflow.md` · 核心 Skill：`SKILL.md`
- 授权范围：Governance / Tooling / Validation（任务书 §8）
- 负责人边界（本轮明确）：**最后一次基础 Skill 建设 + 可靠性验收**；之后直接用现有工作流，核心 Skill 作统一入口，**不再每阶段建新 Skill**；**工作流治理验收 ≠ 放行 M3/M4**，M2 变形质量单独推进。

## EL-01 Requirement Intake

意图：把 PAE AI 工程工作流从"文件体系已建立"推进到"具备可靠执行能力、经真实场景验证、可长期投入使用"，并统一验收。
约束：单父级计划统筹；先分解再实施；WP 须有输入/输出/白名单/测试/证据/验收/停止条件；负向测试用隔离 sandbox；不自动 commit/push；不改生产代码/Android/PAHT v3/LegacyRigV1/JNI/UBO/64B/mode-3-4/已接受 ADR；不覆盖历史证据/删未跟踪/reset/clean/stash/merge/rebase/force-push。
未知/初始授权：宿主自动加载与跨 AI 兼容可能 NOT VERIFIED；M6/DQS 本轮不实施，仅提案。

## EL-02 Requirement Analysis

- 编排器 Fail-Open 已在上一轮（PAE-ROUND-ORCHESTRATOR-HARDEN-01）修复并 22/22 实测；本轮 WP-01 补齐任务书 18 项负向用例（缺 build-fail/wp3/host/remote-ahead）。
- 状态漂移实测：STATUS/MASTER-PLAN 记 `d40e213`，current-project-state 记 `e636b8c`，代码已至 `c7acdc3`（含 M2 pose-frame 修复 90fc176/a1739b0 + 工作流 f2761ee/c7acdc3）。
- 宿主技能已注册（`C:\Users\Giant\.qwenworkcn\skills\pae-project-development\SKILL.md`，68 行精简入口）；MCP qwoffice 可发现/调用（docview_getlist 实测返回）。
- 区分数学 Gate（PASS）与 M2 整体变形质量（TECHNICAL PARTIAL）；不得混淆。

## EL-03 Requirement Specification（验收准则）

REQ-WA-01：有且只有一个权威项目开发 Skill（统一入口）。
REQ-WA-02：统一 EL-01..14 生命周期；需求可分解 Project→Phase→WP→Task。
REQ-WA-03：编排器 Fail-Closed，18 项负向用例真实运行通过（原始日志）。
REQ-WA-04：八场景有真实可复核结果；未执行如实 NOT VERIFIED。
REQ-WA-05：QwenWork 宿主加载/Tools/MCP 有可复核证据；跨 AI 单独记录。
REQ-WA-06：状态板与最新代码/证据对齐（带 SHA/时间，保留历史）。
REQ-WA-07：AGENT.md/ADR 权威未破坏；无重复权威；负结果保留。
REQ-WA-08：新 Agent 仅靠仓库入口即可继续。
REQ-WA-09：工作流验收与 M3/M4 放行解耦（明确边界）。

## EL-04 Project Breakdown

```
PAE-WORKFLOW-ACCEPTANCE-01 (Project)
└─ Phase WA（单阶段，治理验收）
   ├─ WP-00 Baseline Audit            (只读)
   ├─ WP-01 Orchestrator Harden       (bug-fix-workflow)
   ├─ WP-02 E2E 8 Scenarios           (new-feature/bug-fix/integration/release)
   ├─ WP-03 Host/MCP Adapter          (host validation)
   ├─ WP-04 Status Reconciliation     (governance)
   └─ WP-05 Integration & Acceptance  (engineering-round, Gate A-E)
```
依赖：WP-00 → WP-01 → WP-02/WP-03（可并行）→ WP-04 → WP-05。

## EL-05/06 Phase Plan

沿用 MASTER-PLAN M1–M8（不另建平行路线）；本治理任务独立于人体技术里程碑。白名单见各 WP。停止条件：超授权/需改生产代码/需改正式 ADR/需外部服务权限 → BLOCKED/NOT VERIFIED，保留已完成结果。

## EL-07/08 WP / Task 清单

### WP-00 Baseline Audit
- 输入：仓库/远端/宿主/MCP 现状。输出：`PAE-WORKFLOW-BASELINE-AUDIT.md`。
- 白名单：只读。测试：核对 AGENT.md 哈希/ADR 未改/远端 SHA。证据：实测命令输出。
- 验收：事实齐全且本轮真实。停止：网络不可用→远端标 NOT VERIFIED（不假设）。
- Task：00.1 本地/远端核对 · 00.2 文件/技能/宿主/MCP 盘点 · 00.3 文档 SHA 漂移识别。

### WP-01 Orchestrator Harden
- 输入：Fail-Open 缺陷清单（18 负向）。输出：加固 `pae_round.ps1` + `pae_round_tests.ps1` + 正/负日志 + `PAE-ROUND-ORCHESTRATOR-HARDEN-REPORT.md`。
- 白名单：scripts/pae_round.ps1、scripts/pae_round_tests.ps1、scripts/README.md、references/tool-and-mcp-integration.md。测试：18 负向 + 正向，隔离 sandbox。
- 验收：18/18 负向正确 FAIL/BLOCKED + 正向 PASS + 真实仓库回归。停止：不得在真实仓库制造破坏状态。
- Task：01.1 补 build-fail/wp3/host/remote-ahead 用例 · 01.2 实测 · 01.3 报告。

### WP-02 E2E 8 Scenarios
- 输入：A–H 场景。输出：`PAE-WORKFLOW-E2E-VALIDATION.md` + 场景证据。
- 白名单：工作流/模板/报告（只读权威 + 生成计划工件）。测试：每场景记录 ID/输入/Skill/Workflow/工具调用/期望/实际/结果/PASS-FAIL-PARTIAL-NOT VERIFIED。
- 验收：八场景真实结果；模拟≠实际工程执行。停止：未授权不实施生产代码。
- Task：02.A–02.H 逐场景。

### WP-03 Host/MCP Adapter
- 输入：宿主注册/MCP/跨 AI。输出：`PAE-AGENT-HOST-ADAPTER-REPORT.md`。
- 白名单：只读宿主文件 + MCP 只读调用 + 报告。测试：11 项宿主检查。
- 验收：可复核证据；不可用标 NOT VERIFIED。停止：不声称所有 Agent 兼容。
- Task：03.1 宿主注册/加载 · 03.2 Tools/MCP 实调 · 03.3 跨 AI（NOT VERIFIED）。

### WP-04 Status Reconciliation
- 输入：MASTER-PLAN/STATUS/快照/负结果库。输出：`PAE-WORKFLOW-STATUS-RECONCILIATION.md` + 更新动态快照。
- 白名单：current-project-state.md、development-roadmap.md、known-failures-and-anti-patterns.md、tool-and-mcp-integration.md、STATUS（仅必要时）。**不改写 MASTER-PLAN 里程碑定义/ADR**。
- 测试：状态带 SHA/时间，保留历史。验收：消除漂移，数学≠整体。停止：不静默改正式计划。
- Task：04.1 漂移报告 · 04.2 快照更新 · 04.3 负结果库补充。

### WP-05 Integration & Acceptance
- 输入：WP-00..04 成果。输出：`PAE-WORKFLOW-ACCEPTANCE-REPORT.md`（Gate A-E）+ 2 提案 + git diff + 未解决清单。
- 白名单：报告/提案。测试：Gate A-E 逐项。验收：IMPLEMENTED/VERIFIED/ACCEPTED/PARTIAL/NOT VERIFIED/BLOCKED 分明。
- Task：05.1 Gate A-E · 05.2 M6/DQS 提案 · 05.3 diff/未解决 · 05.4 治理注记（统一入口/最后建设/验收≠M3M4）。

## EL-14 Replanning

本轮后**冻结基础 Skill 结构**：后续开发直接用 new-feature/bug-fix/research/rig-skinning/android/engineering-round 工作流，核心 Skill 统一入口选择工作流/模板，不再每阶段建新 Skill。M6/DQS 独立提案另行授权。