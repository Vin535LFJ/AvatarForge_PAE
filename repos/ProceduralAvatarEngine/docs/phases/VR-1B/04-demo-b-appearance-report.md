# PAE Human Avatar Demo B — 数字人外观（穿衣有发，真机证实）

- 日期：2026-11-29 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `eb64b81`（D1 已入库）
- 任务：Demo B / D2 外观（让 mode-5 灰模型变成穿衣有发的数字人）· 负责人裁决：产品成果优先、少做决定、不无限调参
- 状态：**IMPLEMENTED + DEVICE VERIFIED**（外观闭环真机跑通，随姿态变形）；眼睛/腰缝为已知外观质量项
- 设备：nunai_max（Mali-T860，GLES 3.2）

## 1. 交付的可观察成果

mode-5 数字人不再是单色灰模型，而是**有头发、上衣、裤子、肤色**的完整外观，并随视频/合成姿态实时变形：

```
视频/摄像头 → ML Kit → MotionRuntime → mode-5 PAHT 动态蒙皮
   → 皮肤 + 头发壳 + 上衣壳 + 裤子壳（同一 palette 蒙皮）→ 穿衣数字人动态姿态
```

- **合成举臂**：双臂举 ~75°，灰衣袖**随臂同步抬起**（`appearance-arms-synthetic.png`）。
- **视频驱动**：`pae_test_video.mp4` → 非对称动态姿态（行走/平衡），衣裤随躯干/膝部变形（`appearance-video-driven.png`）。
- **静态参照**：bind 站立，短发/灰长袖/深色裤/肤色（`appearance-bind.png`）。
- 设备日志：`dynamic human appearance: eyes=1044 hair=370 shirt=2051 pants=1751 total=18596`；`verts=18596 tris=36666 mappedBones=20 weighted=13380`。

## 2. 实现（加法，冻结契约零改动）

| 新增/修改 | 内容 |
|---|---|
| `HumanAppearanceBuilder.h/.cpp`（新） | `applyAppearance`：在 `buildDynamicHumanMesh` 后追加眼睛/头发壳/上衣壳/裤子壳；壳顶点**复制对应 body 顶点的 joints/weights**，沿法线偏移厚度，`color.w` 标材质 |
| `RenderThread.cpp`（加法） | mode-5 几何构建后调用 `applyAppearance`；设 uSkin/uHair/uCloth/uEye/uPants 材质色 |
| `native/CMakeLists.txt` | 注册 `HumanAppearanceBuilder.cpp` |
| `tests/unit/demo_appearance_probe.cpp` + `tests/CMakeLists.txt`（新） | 宿主确定性诊断：region 普查 + 壳权重 + 举臂位移 |

**材质约定（零 shader 改动）**：shader 按 `color.w` 选色——0 skin / 1 hair / 2 shirt / 3 eye / 4 ink / 5 pants。

**复用未改**：PAHT 适配器（`HumanTemplateRigAdapter`）、ML Kit 姿态链、MotionRuntime、UBO[22]、64B packing、skinned shader、computePose、`generateEllipsoid`/`HeadLandmarks`（眼睛）。

**冻结契约核实零 diff**：LegacyRigV1、UBO[22]/64B、JNI ABI、motion/、mode-3/mode-4 默认、PAHT v3 字段语义。外观为独立加法层。

## 3. 关键设计点与确诊

- **衣服随骨变形**：壳顶点复制 body 顶点权重 → 与 body 共享 palette → 同步蒙皮。
- **确定性宿主证明**（`host-appearance-probe.txt`）：左臂绕 Z 举 75°，`bodyUpperArmMaxDisp=0.3016 m`，`shirtShellMaxDisp=0.3070 m` → **CLOTHING DEFORMS**。壳权重非平凡（如 joints=(3,4,10,5) w=(0.435,0.320,0.176,0.068)）。
- **一次真机误判已排除**：早期截图衣袖"停在 T-pose"系**设备 APK 旧版**（发际线修复前 hair=1203）；重装当前源码（hair=370, pants=1751）后衣袖随臂。视觉模型对袖子读数曾自相矛盾，以宿主确定性 probe 为准。
- region 枚举 host/Android 顺序一致，标签覆盖四肢（UpperArm=603, Thigh=644, LowerLeg=311）。

## 4. 已知外观质量项（不阻塞 B，归后续）

- **眼睛**：当前为暗缝，无可见巩膜/虹膜；需面部表面投影拟合（更深项）。已按指示停止反复调参。
- **腰缝/袖口几何缺口**：区域边界处壳覆盖不连续，腰际露少量皮肤。已尝试裤子选区加 Abdomen 重叠上衣下摆；残余薄缝记为已知遗留，不再无限调参。
- **举臂腋窝内塌**：M2 权重边界（H1–H4 四路证伪），沿用 D1 结论后置。

## 5. 证据

`evidence/demo-b/`：
- `images/appearance-bind.png`（静态）、`appearance-arms-synthetic.png`（合成举臂，袖随臂）、`appearance-video-driven.png`（视频驱动动态）。
- `host-appearance-probe.txt`（确定性变形证明 + region 普查 + 壳权重）。
- 设备日志：`dynamic human appearance ... total=18596` / `mappedBones=20 weighted=13380`。

## 6. 下一步（沿用现有计划，不再重规划）

- **D3 定制**：AppearanceProfile 2–3 人物预设切换（发色/肤色/衣色）。
- **D4 真机交付**：摄像头/视频/人物切换/性能/已知限制汇总。
- 眼睛面部投影、腰缝/腋窝极端姿态质量：后续专项。