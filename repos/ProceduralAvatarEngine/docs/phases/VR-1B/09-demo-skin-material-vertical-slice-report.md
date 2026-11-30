# PAE Demo 皮肤材质垂直切片 — 塑料感→自然柔和光泽（真机 Before/After）

- 日期：2026-11-30 · 分支 `poc-sm/shape-model-v2` · 基线 HEAD `3454786`（已同步远端）
- 依据：`docs/visual-reference/PAE-VISUAL-REFERENCE-PACK-01.md`（用户已接受视觉参考）+ M7 计划（08）
- 状态：**IMPLEMENTED / DEVICE VERIFIED**（皮肤材质差距缩小）；**脸几何仍未达视觉验收**
- 设备：nunai_max（Mali-T860，GLES 3.2）

## 1. 本轮选定垂直切片

按参考包优先级（纹理链路已通→脸结构/材质），且参考包**禁止再调眼球椭球**，选**皮肤材质 PBR 升级**消除"塑料皮肤"差距（参考包统一目标明确"皮肤不呈塑料感"）。

## 2. 实现（加法，冻结契约零改动）

`native/renderer/RenderThread.cpp` skinned fragment shader 皮肤分支：
- **柔和镜面**：roughness 0.42→0.50，specStrength 0.18→0.10（消除额头硬白 glare，改为宽柔皮肤光泽）。
- **肤色活力**：采样 CC0 皮肤贴图后轻微饱和提升（mix luma 1.10）+ 暖度（×1.04,0.99,0.96），避免苍白。
- **SSS 近似**：wrap 漫反射 + 背光暖透光（vec3(0.55,0.22,0.18) 小幅度）。
- 保留旧 Blinn-Phong 路径（其他材质不变）作回归对照。

**冻结契约零 diff**：64B 顶点格式、UBO[22]、LegacyRigV1、JNI ABI、PAHT v3、mode-3/4。

## 3. 失败实验（如实记录，已移除）

**程序化毛孔 bump**（surface-gradient/Mikkelsen 式，无需切线）：尝试强度 0.35/0.02/0.001/0.0001。结论：**程序化噪声 bump 根本不像毛孔**——强度高呈"海绵/灰泥/陨石坑"，强度低不可见；且均匀铺满全脸（含眼睑唇）不符合真实毛孔分布（鼻颊集中）。参考包要求**离线烘焙法线贴图**（MikkTSpace），程序化噪声非正解。**已移除**，不留伪细节。

## 4. 真机 Before/After（固定相机/姿态/光照/分辨率）

`evidence/demo-skin-material/images/`：
- before-plastic-face/body.png（上一版：硬镜面塑料感）
- after-natural-face/body/front.png（本版：柔和自然光泽）
- uv-checkerboard-front/face.png（Task1 UV 调试）

视觉模型判定（after）："皮肤读作自然人类皮肤柔和光泽，避免塑料/蜡感，可接受风格化游戏角色"。

## 5. 性能 / 构建（实测）

- BUILD SUCCESSFUL（assembleDebug，arm64-v8a）。
- PAE_STATS：fps≈48–55，frame_ms≈18–21，draw_calls=5，triangles=39724，p95≈21ms，p99≈22.8ms。
- 皮肤贴图 2048² RGBA8+mipmap（≈22MB GPU 含 mip）；APK 增量≈4.3MB（skin_bronze.png）。

## 6. UV 发现（Task1）

棋盘格显示脸岛 UV 尺度/扭曲与身体不一致（MakeHuman 脸岛特性）；贴图脸岛五官与 PAHT 头 UV 未对齐（故五官仍用几何）。UV 接缝/逐角对应需后续专业离线核对。

## 7. 剩余视觉差距（诚实，按参考包）

1. **脸几何（主导）**：眼窝/眼睑/鼻梁/唇结构不足，眼睛贴面、比例欠佳——参考包明确这是几何问题，材质修不了，需离线专业制作或 PAE 网格流程（非椭球堆砌）。
2. **头发**：仍块状头壳，无发型轮廓/发束层次。
3. **服装**：连续但缺布料质感/褶皱/独立结构细节。
4. **皮肤微观**：缺真正烘焙法线贴图（毛孔），当前仅柔和光泽+贴图。
5. 实时阴影/AO 未做。

## 8. 结论

本轮缩小了**皮肤材质**差距（塑料→自然柔和光泽，真机可确认）。**脸几何是下一个最大差距**，需专业离线资产制作（参考包允许 Blender 等离线工具，运行时仍自有）。未达整体视觉验收。