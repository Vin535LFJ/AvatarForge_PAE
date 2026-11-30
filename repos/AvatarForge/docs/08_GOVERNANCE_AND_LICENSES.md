# 08 — 项目治理、外部资产许可与安全

## 1. 开发治理

- 单一主路线、单一权威架构文档和单一状态板。
- 每个任务必须定义 Goal / Scope / Dependencies / Allowed Paths / Forbidden Paths / Input / Output / Tests / Evidence / Acceptance / Stop Conditions。
- 任何 AI Agent 默认先只读审查；未明确授权不得修改源码、提交、推送或改动项目文件。
- 生产实现必须在独立分支或隔离工作树；禁止覆盖用户未提交更改。
- 实现完成后单独执行 code review，再做 retro；不要由同一个 Agent 自我宣称全部通过。
- 不接受只有文档/接口/空壳而没有可运行证据的“完成”。
- 文档变更必须伴随阶段决策或结果，不为每次探索新增一套平行路线文档。

## 2. 资产合规流程

对每个模型、权重、贴图、音频、参考图、训练数据和生成输出记录：
- source URL / creator / provider；
- exact version / commit / model revision / SHA256；
- code license；weight/model license；asset/texture license；dependency licenses；
- permitted use: research / non-commercial / commercial / redistribution / modification；
- attribution / notice requirements；territory / revenue / user-count conditions；
- whether output may be redistributed or used in user-generated content products；
- review owner / date / decision。

代码许可不等于模型权重许可；模型权重许可不等于训练数据许可；一张参考图可以观察不代表可以复制、分发或用于训练。

## 3. 已知候选许可快照（截至 2026-11-30）

| 资源 | 当前查到的许可/说明 | 结论 |
|---|---|---|
| MHR GitHub 项目 | README 标示 Apache-2.0 | 优先研究；仍核对下载模型资产和依赖包的具体许可 |
| TRELLIS.2 code/model | 官方 README 标示 MIT；部分依赖另有许可 | 可优先做离线实验；核验权重下载和所有依赖 |
| Hunyuan3D 2.1 | Tencent Hunyuan 3D 2.1 Community License + 第三方依赖条款 | 非默认商业可用；先审协议和使用地域/分发限制 |
| Stable Fast 3D | Stability AI Community License（包含收入门槛条款） | 商业计划明确前先审许可 |
| SMPL-X | 官网独立模型许可/条款 | 不把其科研下载权限当作可再分发许可 |
| DECA / ECON | 每个项目、权重、数据和关联模型单独检查 | 只作为候选研究，未审批不打包 |
| MetaHuman | Epic 当前 MetaHuman / Unreal 相关协议 | 视觉参考优先；引擎外导出和分发必须核验 |
| 参考图片/电影画面 | 各自版权人/平台条款 | 视觉观察不等于拥有复制、训练或分发权 |

## 4. 用户图片保护

- 仅处理用户拥有权利或明确授权的照片/视频。
- 默认不将用户图片或生成资产用于模型训练。
- 上传、保存、删除、云端推理和日志保存期限应在产品层透明说明。
- 对真人照片要提供数据删除能力和本地处理选项；服务端处理必须经过明确同意。

## 5. 依赖管理

- `third_party/` 中每个依赖有版本、来源、许可证、修改记录和安全更新策略。
- 禁止直接复制未确认许可的 PAE 文件或资产进入新项目。
- Python AI Pipeline 和 C++ Runtime 用独立环境与依赖清单；不将 CUDA/PyTorch 大依赖带进 Android 包。
- 生成服务/API 要考虑稳定性、成本、速率、隐私和输出许可；不把外部托管服务当作唯一核心链路。
