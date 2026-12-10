# AvatarForge V0 — East Asian Male 3D Preview

本目录实现一个浏览器 3D 预览切片：加载 Mint 发布的完整 CC0 GLB，支持拖拽旋转、缩放、自动旋转和 7 组固定相机预设。

## 打开

在此目录运行：

    python -m http.server 8000

浏览器访问 http://127.0.0.1:8000 。页面需要网络连接，以读取 Google model-viewer CDN、Mint GLB 和发布方参考图；无需 Mint 登录、无需购买/订阅。

## 文件

- index.html — 交互式实时 GLB 预览。
- provenance.json — 来源、发布方声明的许可、资产规格和未验证项。
- Front/Side/Back 缩略图由 Mint 发布页提供，是同一 GLB 的发布方渲染图，不是本项目本轮截图。
- 固定机位：Front / 3-4 / Side / Back / Face / Eyes / Hair。

## 来源与许可

Mint model page: https://mint.gg/free-3d-models/realistic-young-asian-man
GLB: https://cdn.mint.gg/owned-artifacts/2b6514faa3208b8467ac367890c1b15d9246a5399dcf2d9813ba639a95f6b8f9
CC0 deed: https://creativecommons.org/publicdomain/zero/1.0/

Mint page reviewed 2026-12-10 says the mesh and all three embedded textures are CC0 1.0, with modification and redistribution permitted. This commit references the CDN GLB rather than copying it; binary hash and embedded texture content were not independently inspected in this environment.

## Scope

The published asset is a static mesh: 1 mesh, 1 material, 3 embedded textures, 18,950 triangles; no skeleton, skin weights or animation. It is a complete static appearance sample, not an animated production avatar and not a PAE Android integration. No PAE files, ADRs, PAHT v3 semantics, JNI/Rig ABI or Android asset policies are changed.

## Capture evidence

Use the 7 camera buttons and save actual local browser screenshots to:

    repos/AvatarForge/preview/v0-east-asian-male/captures/

Suggested names: front_full.png, three_quarter_full.png, side_full.png, back_full.png, face_front.png, eyes_closeup.png, hair_closeup.png. The camera target presets are initial values estimated from the publisher's 1.91 m height; check framing manually. The screenshots in the Mint page are not project QA evidence.