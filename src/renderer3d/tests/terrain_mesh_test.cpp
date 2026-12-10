/* Open3D terrain prototype tests; GNU GPL-2.0-only. */
#include "../terrain_mesh.h"
#include <cassert>
#include <iostream>

using open3d::BuildTerrainTile;
using open3d::CornerHeights;

int main()
{
    constexpr std::array<std::uint32_t, 6> ns{0, 1, 3, 0, 3, 2};
    constexpr std::array<std::uint32_t, 6> we{0, 1, 2, 1, 3, 2};
    // All 15 ordinary slope masks, excluding the all-raised equivalent of flat.
    for (unsigned mask = 0; mask < 15; ++mask) {
        const CornerHeights h{
            static_cast<std::uint8_t>((mask >> 3) & 1),
            static_cast<std::uint8_t>(mask & 1),
            static_cast<std::uint8_t>((mask >> 2) & 1),
            static_cast<std::uint8_t>((mask >> 1) & 1),
        };
        const auto mesh = BuildTerrainTile(2, 3, h);
        assert(mesh.vertices[0].x == 32 && mesh.vertices[0].y == 48);
        assert(mesh.vertices[3].x == 48 && mesh.vertices[3].y == 64);
        assert(mesh.vertices[0].z == h.north * 8);
        assert(mesh.vertices[1].z == h.west * 8);
        assert(mesh.vertices[2].z == h.east * 8);
        assert(mesh.vertices[3].z == h.south * 8);
        const bool split_we = mask == 2 || mask == 8 || mask == 7 || mask == 13 || mask == 10;
        assert(mesh.indices == (split_we ? we : ns));
        for (unsigned i = 0; i < 6; i += 3) {
            const auto a = mesh.vertices[mesh.indices[i]];
            const auto b = mesh.vertices[mesh.indices[i + 1]];
            const auto c = mesh.vertices[mesh.indices[i + 2]];
            assert((b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x) > 0);
        }
    }
    // Four steep slopes are planar; the highest corner is two height levels up.
    for (const CornerHeights h : std::array<CornerHeights, 4>{{
        {2,1,1,0}, {1,2,0,1}, {1,0,2,1}, {0,1,1,2}}}) {
        assert(BuildTerrainTile(0, 0, h).indices == ns);
    }
    // Adjacent tiles agree exactly on shared-edge vertices.
    const auto left = BuildTerrainTile(0, 0, {0,1,0,1});
    const auto right = BuildTerrainTile(1, 0, {1,2,1,2});
    assert(left.vertices[1].x == right.vertices[0].x);
    assert(left.vertices[1].y == right.vertices[0].y);
    assert(left.vertices[1].z == right.vertices[0].z);
    assert(left.vertices[3].z == right.vertices[2].z);
    std::cout << "19 slope cases and shared edge passed\n";
}
