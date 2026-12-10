# Open3D v0.1.0 — terrain preview (pre-alpha)

## Status

CPU terrain and camera tests pass under GCC C++20. The Windows Direct3D pass and integration patch are implemented but have not been compiled or run on Windows. This is not a playable 3D release.

## Source import

This GitHub repository contains the Open3D additions and an integration patch; it does not yet contain the full upstream tree. Import the exact user-provided OpenTTD snapshot (see OPEN3D.md), preserving its license and attribution. Keep the Open3D files, then run `git apply --check patches/0001-driver-integration.patch` and `git apply patches/0001-driver-integration.patch`. The complete source package distributed in the development conversation already has the patch applied; do not apply it twice.

## Windows build and launch

Follow upstream COMPILING.md for Visual Studio 2022, the Windows SDK and vcpkg. Build the x64 CMake project and verify D3D11_FOUND is true.

From the directory containing the compiled executable, launch:

```powershell
.\openttd.exe -v "win32-d3d11:open3d,yaw=45"
```

Start or load a game. The experimental inset is drawn in the lower right. Change the startup yaw parameter to 0, 90, 180 or 270 to inspect another view. Launch with `-v win32-d3d11` to use classic rendering without the preview.

## Design and limitations

- Capture up to 64 x 64 central map tiles at 250 ms intervals while the game-state lock is held. GPU work happens after releasing the lock.
- Use 16 world units per tile, 8 units per height level and a Z-up world.
- Upload indexed geometry only when the captured region changes. Use a depth buffer and height-based terrain shading. The orthographic camera fits the captured terrain.
- The preview overlays the classic framebuffer. It is not an interactive viewport; mouse clicks still affect the underlying game. It may cover existing windows. No interactive camera, water, vehicles, infrastructure, foundations, or NewGRF materials yet.
- Shader/resource errors disable the preview for the session and leave the classic path active.
- No savegame or simulation-format changes are intended.

## Verification

From the source root, build the independent tests without OpenTTD dependencies:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -pedantic src/renderer3d/tests/terrain_mesh_test.cpp -o terrain_mesh_test
./terrain_mesh_test
g++ -std=c++20 -Wall -Wextra -Werror -pedantic src/renderer3d/tests/terrain_region_test.cpp -o terrain_region_test
./terrain_region_test
```

Both tests passed, including with UBSan. The integration patch applies to the supplied source and the Linux dedicated CMake configuration succeeded; this is not a full game build or Windows test.

Next: Windows D3D11 compilation and runtime validation, then a proper interactive game viewport.
