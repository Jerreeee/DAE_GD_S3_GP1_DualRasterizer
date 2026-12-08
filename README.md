# Dual Rasterizer (C++20 / DirectX 11)

One renderer with two pipelines: a **software rasterizer on the CPU** and a **DirectX 11 pipeline on the GPU**. Both render the same scene, and you can switch between them at runtime to compare their output and performance.

## Project Info

| Field    | Value |
|----------|-------|
| Name     | Denayer Jeroen |
| Course   | Graphics Programming 1, Howest DAE |
| Language | C++20 |
| APIs     | DirectX 11, DXGI, SDL2 |

---

## How It Works

**CPU path (software rasterizer)**
- Vertex transformation and perspective projection
- Frustum culling and NDC to screen-space conversion
- Triangle rasterization over each triangle's bounding box, with a depth buffer
- Pixel shading: Lambert diffuse and Phong specular, with normal mapping
- Back, front or no face culling

**GPU path (DirectX 11)**
- The same meshes rendered with vertex and pixel shaders through the DirectX 11 Effects framework
- Switchable sampler states: point, linear and anisotropic filtering
- A separate fire effect mesh that can be toggled on and off

---

## Code Design

- The renderer owns both paths and switches between them at runtime, so the same scene goes through either pipeline
- Effects use a small class hierarchy (`EffectBase`, `EffectSimple`, `EffectAdvanced`) around DirectX 11 effect techniques and their shader variables
- Own math types (`Vector2/3/4`, `Matrix`, `ColorRGB`) used by the CPU path
- CPU debug tools: mark a pixel (P) and break on it (B) to step through the software pixel shader for exactly that pixel

---

## Controls

**Camera**
- WASD / arrow keys: move, Space / C: up / down, Left Shift: faster
- Mouse: LMB drag moves forward/back and turns, RMB drag looks around, LMB + RMB drag moves up/down
- R: reset camera

**Shared**
- F1: switch between CPU and GPU
- F2: toggle mesh rotation
- F9: cycle cull mode (back, front, none)
- F10: toggle uniform clear color
- F11: toggle FPS printing

**GPU only**
- F3: toggle fire effect mesh
- F4: cycle sampler state (point, linear, anisotropic)

**CPU only**
- F5: cycle shading mode (observed area, diffuse, specular, combined)
- F6: toggle normal map
- F7: toggle depth buffer view
- F8: toggle bounding box view
- P: set debug pixel, B: toggle break on debug pixel

---

## Requirements

- Windows with DirectX 11
- CMake 3.27+
- A C++20 compiler (Visual Studio)
