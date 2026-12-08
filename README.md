# Pathogen Engine v0.1
A DirectX 12 quad and texture viewer, made for the Game Engines course (First Assignment).

GitHub: https://github.com/issilvestre357/Game_Engine

On startup the engine loads a texture from the `Assets` folder (DDS, PNG, JPG, TGA or BMP) and shows it on a quad at the origin, with a grid and axis.

## Controls
| Input | Action |
|---|---|
| Right mouse + move | Look around |
| Right mouse + W A S D | Fly forward / back / left / right |
| Right mouse + Q / E | Fly down / up |
| Shift (while flying) | Double speed |
| Arrow keys | Turn the camera |
| Mouse wheel | Zoom |
| Alt + right mouse drag | Zoom |
| Left or middle mouse drag | Pan |
| Alt + left mouse + move | Orbit around the quad |
| F | Focus on the quad |
| Alt + F4 | Quit |

Camera input is ignored while the mouse or keyboard is being used by an editor window.

## Editor
- **Main menu**: File → Quit; Windows → show/hide each window; Help → Open GitHub page, About
- **Texture Viewer Options**: FPS and frame time, FPS cap, show grid / show axis, sampler mode (Linear or Point, Wrap or Clamp)
- **Console**: all engine log messages
- **Configuration**:
  - Application: framerate and milliseconds graphs, engine init time
  - Window: size, VSync toggle
  - Camera: horizontal FOV, near/far plane, move speed, mouse sensitivity
  - Hardware: CPU cores, system RAM, GPU name, VRAM
- **Properties**: texture path, size, mip levels and format; camera position; current sampler
- **About**: engine name, version, author and libraries

## Extra features
- FPS cap, 60 by default: preset buttons for 30 / 60 / 90 / 120 and a slider from 1 to 240
- Console window that captures the engine's log
- Configuration window with live graphs, camera settings and hardware info
- Properties window with texture and camera information
- Main menu bar with a link to the GitHub page
- If start-up fails, a message box explains it instead of the app closing silently
- Alt+F4 closes the window; Alt alone does not open the window menu

## Notes for teachers
- If the texture has no mipmaps, they are generated with DirectXTex when it loads.
- The camera keeps its front/up vectors rotated with quaternions and uses a HOR+ field of view: the horizontal FOV stays fixed and the vertical FOV follows the window's aspect ratio, so resizing never stretches the image.
- Modules, in update order: Input, D3D12, Resources, ShaderDescriptors, Sampler, Camera, Render, Editor.
- The Release build uses the static runtime (/MT), so it runs without Visual Studio installed.

## Third-party libraries
Dear ImGui, ImGuizmo, DirectXTex, DirectXTK, tinygltf, WinPixEventRuntime, debug-draw. Their licences are in the `Licences` folder of the release.

## Licence
MIT, see `LICENCE.md`.
