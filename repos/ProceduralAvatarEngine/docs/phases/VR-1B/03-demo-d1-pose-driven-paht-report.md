# PAE Human Avatar Demo D1 — 视频/姿态驱动 PAHT 完整人体（真机证实）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `47284e9`
- 任务：Demo D1（让 PAHT 人体真正动起来）· 负责人裁决：产品成果优先
- 状态：**IMPLEMENTED + DEVICE VERIFIED**（核心 Demo 闭环真机跑通）；外观质量项待 D2
- 设备：nunai_max（Mali-T860，GLES 3.2）

## 1. 交付的可观察成果

**完整 Demo 闭环首次在真机跑通：**

```
视频/摄像头 → ML Kit 33 关键点 → MotionRuntime 重定向+平滑
   → mode-5 PAHT 动态蒙皮（20 骨→22 骨 palette）→ 肤色完整人体动态姿态
```

- **合成姿态验证**：mode-5 双臂从 bind 下垂举到 ~75–85°（`mode5-arms-synthetic.png` vs `mode4-bind.png`）。
- **视频驱动验证**：`pae_test_video.mp4` → ML Kit 推理 25 帧 → PAHT 人体呈非对称动态姿态（右臂屈肘扶髋、左臂外展、双腿分开屈膝），肤色渲染（`mode5-video-driven.png`）。
- 性能：47–50 fps，26,756 三角形，draw_calls=5。
- 模板加载：`verts=13380 tris=26756 mappedBones=20 weighted=13380`（20 骨全映射、13380 顶点全加权）。

## 2. 实现（加法，冻结契约零改动）

| 新增/修改 | 内容 |
|---|---|
| `HumanTemplateRigAdapter.h/.cpp`（新） | PAHT 20 骨 core 名→BoneId 映射；PAHT 关节头→BodyJoints（ground 对齐）；Top-4 权重重映射到 BoneId；复用 `buildHumanoidSkeleton`（纯平移 bind） |
| `RenderThread.cpp/.h`（加法 mode-5） | `ensureTemplateSkinnedGeometry`（缓存 rig/weights/skeleton）；mode-5 draw 分支用动态 palette + skinned shader；clamp 0..5；stats |
| `MainActivity.kt`（加法） | 模式循环 %6；`debug_generator` 0..5；`debug_no_camera` 确定性测试钩子 |
| `native/CMakeLists.txt` | 注册适配器源文件 |

**复用未改**：ML Kit 姿态链（PoseProviderAdapter/VideoPoseSource/PoseFrameCodec/nativePushPose）、MotionRuntime/retargetPose/OneEuro、UBO[22]、64B packing、skinned shader、computePose。

**冻结契约核实零 diff**：LegacyRigV1（skeleton/）、UBO[22]/64B（renderer/gl/）、JNI ABI（cpp/）、motion/、mode-3/mode-4 默认、PAHT v3 字段语义。mode-5 为独立加法分支。

## 3. 关键设计点

- PAHT 存储 20 骨 core + Top-4 权重 + UV，20≤22 适配冻结 UBO[22]。
- 蒙皮变形是绕关节头旋转，与 bind 帧约定无关 → 纯平移 LegacyRigV1 bind 自洽，无需新姿态求解器。
- 渲染顶点与模板顶点 1:1，权重按索引直接应用。

## 4. 已知质量项（不阻塞 D1，归 M2/D2）

- **举臂腋窝内塌**：胸腔/腋窝顶点在举臂时内塌（M2 权重边界问题，TRIAGE/诊断已归因）。Demo 正常动作范围（≤90°）可观察，极端姿态质量后续专项。
- 外观仍为单色皮肤（无纹理/眼睛/头发/服装）→ D2。

## 5. 证据

`evidence/demo-d1/images/`：mode4-bind.png（静态参照）、mode5-arms-synthetic.png（合成举臂）、mode5-video-driven.png（视频驱动）。设备日志：dynamic human template ready / previewMode=5 / PAE_VIDEO inferred=25 / PAE_STATS fps≈47。

## 6. 下一步（沿用现有计划，不再重规划）

- **D2 外观**：皮肤纹理/眼睛/头发/服装（复用 HairGenerator/ClothingGenerator/FaceGenerator 思路，适配 PAHT）。
- **D3 定制**：AppearanceProfile，2–3 人物预设切换。
- **D4 真机交付**：摄像头/视频/人物切换/性能/已知限制。
- 腋窝/手指极端姿态质量：M2 专项后置。