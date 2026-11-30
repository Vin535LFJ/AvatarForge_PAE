# Prompt 04 — P2A：写实数字人渲染垂直切片

```text
任务：在固定的写实人物 GLB 上，完成写实材质与灯光的独立垂直切片。只有在明确授权后实现。

必须先锁定：同一 mesh/rig、相同相机、相同 pose、相同曝光、同一环境光。先输出 Clay 基准。

目标：从当前资产出发，让角色在正面、45°、侧面、脸部近景和多种灯光下呈现高品质游戏角色观感。

优先实现：
1. 正确的线性/非线性色彩空间，避免 sRGB 双重解码；
2. GGX microfacet BRDF + Fresnel；
3. IBL diffuse/specular 和稳定的阴影；
4. BaseColor、Normal、Roughness、Metallic、AO 通道；
5. 区域化皮肤材质与烘焙微法线，避免全脸随机噪声；
6. 轻量且标明近似性质的 SSS；
7. 独立眼球/角膜/虹膜材质；
8. 头发方向性高光和衣物 sheen 的可行方案。

禁止：
- 几何和材质同时改动却宣称是材质改善；
- 用后处理锐化/噪声遮掩脸部结构问题；
- 把 wrap diffuse 称为完整 SSS；
- 把 Blinn-Phong 称为完整 GGX PBR；
- 用一张正面截图代替多角度验收。

输出固定相机 Clay / BaseColor / Material / Final Lighting 对比，以及材质通道可视化。测量 frame time、draw call、texture memory。任何视觉结论都标出哪些是几何限制、材质限制或灯光限制。
```
