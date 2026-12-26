# Library Walk

A first-person tour of a two-story library, built with C++17 and OpenGL 3.3 for Windows. Take the stairs, pull up a chair, and read a book while the light changes outside.

![Sunlight through floor-to-ceiling windows in the main reading hall](docs/atrium.jpg)

## A short tour

1. **Look outside.** Press `F4` to face the windows, then `Y` twice for rain. Watch the pedestrians open their umbrellas.
2. **Try the reading desk.** Press `3` to sit upstairs, then `B` to open a book. Scroll to turn a page. Close it and open it again to find your place.
3. **Move the light.** Press `F8` for a close view of the lamp and `F3` for night. Hold `J` or `K` to swing its arm and watch the light move across the desk.

<p>
  <img src="docs/rain.jpg" alt="Pedestrians with umbrellas beyond a rain-streaked window" width="49%">
  <img src="docs/lamp.jpg" alt="An articulated lamp illuminating a desk at night" width="49%">
</p>

The controls and help panel are in English. Signs, book pages, and laptop screens in the scene include Chinese text.

## Build and run

Use 64-bit Windows, Visual Studio with **Desktop development with C++**, a recent CMake version compatible with your Visual Studio installation, and an OpenGL 3.3 driver. Run these commands in PowerShell with a Visual Studio generator.

```powershell
git clone https://github.com/JustZiyu/library-walk.git
cd library-walk
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
.\build\Release\LibraryWalk.exe
```

CMake uses an installed GLFW 3.4 package if available. Otherwise, the first configuration downloads the GLFW 3.4 sources and verifies the archive checksum. For offline builds, pass `-DFETCHCONTENT_SOURCE_DIR_GLFW=path/to/glfw-sources` when configuring.

Keep `assets/` and `shaders/` beside the executable. To collect the executable, resources, and documentation in one folder, run `cmake --install build --config Release --prefix out`.

## Controls

| Action | Keys |
| --- | --- |
| Walk, move faster | W A S D, hold left Shift |
| Look around | Right drag or arrow keys |
| Toggle mouse capture, glance sideways | Tab, hold left Alt |
| Fly down or up, return to the floor | Q or E, then F |
| Zoom, reset field of view | Ctrl + wheel, Z |
| Choose a camera, sit or stand | 0–9, R |
| Open or close a book, turn pages | B, wheel or Page Up and Page Down |
| Change time, cycle weather | F1–F3 or T, Y |
| Toggle the glass door or the projector | O, M |
| Toggle the lamp, swing its arm, change brightness | L, J or K, + or − |
| Show the guide, reset the scene, save a screenshot | H, Home, F12 |
| Close the guide or exit | Esc |

## Reproduce the screenshots

Run these commands from the repository root. Each shot uses a hidden OpenGL window and writes a 1600 × 900 BMP to the specified path. Omit `--screenshot` to open that view interactively.

```powershell
$demo = ".\build\Release\LibraryWalk.exe"
& $demo --view 1 --time day --weather clear --screenshot atrium.bmp
& $demo --view 13 --time day --weather rain --screenshot rain.bmp
& $demo --view 12 --time night --weather rain --screenshot lamp.bmp
```

Run `ctest --test-dir build -C Release --output-on-failure` to check the command line and render a rainy frame. Use `-LE graphics` to skip the rendering test on machines without a graphics context.

## Inside the renderer

- [Scene graph](src/Library.cpp) — The lamp's arm, shade, and light share a transform hierarchy. Rotating a joint moves the light with the model.
- [Reading](src/Reading.inl) — The active page bends as it turns. Each book tracks its own page until the scene resets.
- [Rendering](src/Renderer.cpp) — Separate shadow maps handle the building and moving pedestrians. The [fragment shader](shaders/scene.frag) combines daylight, interior lights, and material textures.

## Credits

The renderer uses GLFW, GLAD, Khronos headers, and stb_image. The shader setup was inspired by Angel's `InitShader`. The current implementation shares one compilation and cleanup path for file and embedded shaders.

[Walnut Veneer 02](https://polyhaven.com/a/walnut_veneer_02) by Jenelle van Heerden and [Poly Wool Herringbone](https://polyhaven.com/a/poly_wool_herringbone) by Rico Cilliers and colormass are CC0 textures from Poly Haven. The foliage texture was AI-generated. The original drawing scripts and parts of the implementation used AI assistance. See [third-party notices](THIRD_PARTY_NOTICES.txt) for license texts.
