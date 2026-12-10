/* Open3D terrain prototype; GNU GPL-2.0-only. */
#pragma once

#include <array>
#include <cstdint>

namespace open3d {

// OpenTTD map axes: X and Y horizontal, Z up. Heights are map height levels.
struct CornerHeights {
    std::uint8_t north, west, east, south;
};

struct TerrainVertex {
    float x, y, z;
};

struct TerrainTileMesh {
    std::array<TerrainVertex, 4> vertices;
    std::array<std::uint32_t, 6> indices;
};

// Build two upward-wound triangles for one bare landscape tile.
// Vertex order: N (0,0), W (1,0), E (0,1), S (1,1).
// Match the continuous version of OpenTTD's GetPartialPixelZ slope splits.
// Foundations, half-tile slopes, water and materials are separate future passes.
[[nodiscard]] constexpr TerrainTileMesh BuildTerrainTile(
    std::uint32_t tile_x, std::uint32_t tile_y, CornerHeights h)
{
    constexpr float tile_size = 16.0f;
    constexpr float height_step = 8.0f;
    const float x = static_cast<float>(tile_x) * tile_size;
    const float y = static_cast<float>(tile_y) * tile_size;

    TerrainTileMesh mesh{{{
        {x, y, h.north * height_step},
        {x + tile_size, y, h.west * height_step},
        {x, y + tile_size, h.east * height_step},
        {x + tile_size, y + tile_size, h.south * height_step},
    }}, {0, 1, 3, 0, 3, 2}};

    const int ns = h.north + h.south;
    const int we = h.west + h.east;
    // Planar slopes need no special split. For nonplanar slopes, the equal
    // diagonal separates the flat and inclined halves. Saddles use the low diagonal.
    if (ns != we && h.west == h.east &&
        (h.north != h.south || we < ns)) {
        mesh.indices = {0, 1, 2, 1, 3, 2};
    }
    return mesh;
}

} // namespace open3d
