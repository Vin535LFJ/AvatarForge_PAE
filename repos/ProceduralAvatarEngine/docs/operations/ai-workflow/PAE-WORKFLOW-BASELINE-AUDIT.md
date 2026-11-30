# PAE-WORKFLOW-BASELINE-AUDIT

- 任务：PAE-WORKFLOW-ACCEPTANCE-01 / WP-00
- 日期：2026-11-29 · 只读审计 · 状态：**VERIFIED**（本轮实测）

## 1. 仓库 / 远端（实测）

| 项 | 值 |
|---|---|
| 仓库根 | `E:\AI-Tools\ProceduralAvatarEngine-poc-sm` |
| 本地分支 | `poc-sm/shape-model-v2` |
| 本地 HEAD | `c7acdc300340f3cc47af2eb35cecbfb2fdb01ca7` |
| 远端 poc-sm | `c7acdc300340f3cc47af2eb35cecbfb2fdb01ca7`（ls-remote 实测，==本地） |
| 远端 main | `c539afbec299ed4a066429ea09f9d3d36e67f74d` |
| 远端 feature | `2ac101fd40e533d2f08776cb6f4e9356cd1b25d1` |
| ahead/behind | 0 / 0 |

注：任务书参考 SHA `c7acdc3` 经本轮重新核对**仍是最新**（未假设）。网络曾抖动，单次 ls-remote 成功核实。

## 2. 工作区文件

- tracked modified（4，均为上一轮硬化未提交改动）：`SKILL.md`、`references/tool-and-mcp-integration.md`、`scripts/README.md`、`scripts/pae_round.ps1`。
- untracked：52（含本轮硬化 harness/报告/证据 + 用户自有 `.qoder-input-files/`、`.workbuddy-ai/memory/`、`evidence/character-v6|v7`）。**用户未跟踪文件保留，不删除。**
- 无其他 Agent 近期写入迹象（host src 最近写入 11-28 23:40 为本代理 M2 审计）。

## 3. 根入口 / 权威

| 文件 | 状态 |
|---|---|
| `AGENT.md` | 存在，SHA-256 前缀 `c2d57ca1967da734`，**未改**（Round Acceptance Contract 权威） |
| `AGENTS.md` | 存在（精简入口） |
| `PAE_AI_WORKFLOW.md` | 存在（通用启动入口） |
| ADR-013 / ADR-014 | 未被本轮静默修改 |

## 4. 核心 Skill 目录

`.agents/skills/pae-project-development/`：references **13** / workflows **9** / templates **16** / scripts **3**（pae_round.ps1、pae_round_tests.ps1、README.md）+ SKILL.md + .skill-metadata.yaml。

## 5. 宿主技能注册（实测）

`C:\Users\Giant\.qwenworkcn\skills\pae-project-development\SKILL.md` 存在（7416 字节，68 行精简入口，`name: pae-project-development`），指向仓库权威版本（单一权威多入口，非另维护正文）。
**自动加载/检索**：当前会话技能目录在启动时固定，新注册技能需会话重建后方可检索——本会话无法独立验证自动触发，标 **NOT VERIFIED**（见 WP-03）。

## 6. MCP 可用性（实测）

`qwoffice` 服务器 11 工具可发现；`docview_getlist` 经 schema 获取后真实调用成功（返回 5 个 md preview 文档）。发现→get→call 链路 **VERIFIED**。

## 7. 编排器 / 工具

`pae_round.ps1` 已 Fail-Closed（上一轮硬化）；调用 `tools/human-template-poc/host/build.ps1`、wp3/wp4/ht 测试、ctest、`recompress_png.py`。负向 harness `pae_round_tests.ps1` 用隔离 sandbox。

## 8. 文档 SHA 漂移（实测）

| 文档 | 记录 SHA | 当前代码 | 漂移 |
|---|---|---|---|
| STATUS | `d40e213`（2026-11-28） | `c7acdc3` | 是 |
| MASTER-PLAN | `d40e213` | `c7acdc3` | 是 |
| current-project-state.md | `e636b8c` | `c7acdc3` | 是（明确旧快照） |

远端最新提交含 M2 Pose-frame 修复（`90fc176`/`a1739b0`）+ 工作流（`f2761ee`/`c7acdc3`），已识别。WP-04 负责对齐（保留历史，不改写 MASTER-PLAN 里程碑/ADR）。

## 9. 特别核对结论

- AGENT.md 原样 ✓ · ADR-013/014 未静默改 ✓ · 用户未提交文件未覆盖 ✓ · 未假设远端==本地（实测）✓ · 未以历史报告冒充当前验证 ✓ · M2 修复+证据已识别 ✓。