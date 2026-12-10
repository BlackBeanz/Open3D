# Open3D

A Windows-first, Direct3D 11 real-time 3D renderer for OpenTTD. The existing OpenTTD simulation, savegame format, and classic renderer remain the baseline.

## Status

Foundation (pre-alpha). This repository is being initialized; the upstream source snapshot has not yet been imported here. No playable 3D renderer is available yet.

## Source baseline

- User-supplied archive: OpenTTD-master (2).zip
- CMake project version: 17.0 (development snapshot; exact upstream commit unknown)
- SHA-256: bc30147e104d158f9058bd3c9c12f333624b1a745bc0509c6ad3f69139a4ebb0
- Upstream: https://github.com/OpenTTD/OpenTTD
- Preserve the upstream GPL-2.0-only license, copyright notices and third-party licenses.

## Architecture

Use the existing Windows D3D11 video driver (src/video/d3d11_v.cpp) for device and swap-chain management. Its current Paint() draws a 2D framebuffer quad, not a 3D world. Keep the new renderer opt-in and preserve the existing 2D path.

Terrain reads must occur on the simulation-safe side of the renderer. The map stores the northern corner height of each tile. The other corners are at (x+1,y), (x,y+1), and (x+1,y+1), as shown in src/tile_map.cpp. Map-edge sampling is clamped. Use 16 world units per tile and 8 units per height level, with a shared coordinate convention for meshes and vehicle positions.

## Milestones

1. Import the exact supplied OpenTTD snapshot and establish a Windows x64 CMake build.
2. Add CPU terrain mesh generation and test flat, inclined and steep tiles.
3. Add D3D11 vertex/index buffers, HLSL shaders, depth targets and a camera.
4. Render a live map region, then integrate viewport clipping, UI composition and tile picking.
5. Add infrastructure, vehicles, buildings and performance improvements.

No changes to simulation or savegame formats are intended in the initial milestones.
