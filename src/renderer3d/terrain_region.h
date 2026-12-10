/* Open3D terrain prototype; GNU GPL-2.0-only. */
#pragma once
#include "terrain_mesh.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace open3d {
struct TerrainRegion {
    std::uint32_t x = 0, y = 0, width = 0, height = 0;
    std::vector<std::uint8_t> heights; // (width+1)*(height+1), row-major
    bool operator==(const TerrainRegion &) const = default;
};
struct TerrainGeometry {
    std::vector<TerrainVertex> vertices;
    std::vector<std::uint32_t> indices;
};
// Bound preview cost and always leave the last map row/column for corner sampling.
template<class Sample>
TerrainRegion CaptureRegion(std::uint32_t map_x, std::uint32_t map_y, Sample sample)
{
    if (map_x < 2 || map_y < 2) return {};
    TerrainRegion r;
    r.width = std::min<std::uint32_t>(64, map_x - 1);
    r.height = std::min<std::uint32_t>(64, map_y - 1);
    r.x = (map_x - 1 - r.width) / 2;
    r.y = (map_y - 1 - r.height) / 2;
    r.heights.reserve((r.width + 1) * (r.height + 1));
    for (std::uint32_t y = 0; y <= r.height; ++y) {
        for (std::uint32_t x = 0; x <= r.width; ++x) {
            r.heights.push_back(static_cast<std::uint8_t>(sample(r.x + x, r.y + y)));
        }
    }
    return r;
}
inline TerrainGeometry BuildRegion(const TerrainRegion &r)
{
    TerrainGeometry g;
    if (!r.width || !r.height || r.width > 64 || r.height > 64 ||
        r.heights.size() != (r.width + 1) * (r.height + 1)) return g;
    g.vertices.reserve(r.width * r.height * 4);
    g.indices.reserve(r.width * r.height * 6);
    for (std::uint32_t y = 0; y < r.height; ++y) {
        for (std::uint32_t x = 0; x < r.width; ++x) {
            const auto i = y * (r.width + 1) + x;
            const auto m = BuildTerrainTile(r.x + x, r.y + y,
                {r.heights[i], r.heights[i+1], r.heights[i+r.width+1], r.heights[i+r.width+2]});
            const auto base = static_cast<std::uint32_t>(g.vertices.size());
            g.vertices.insert(g.vertices.end(), m.vertices.begin(), m.vertices.end());
            for (auto index : m.indices) g.indices.push_back(base + index);
        }
    }
    return g;
}
// Three affine rows, matching HLSL float4 constants. D3D clip depth is [0,1].
struct CameraRows { std::array<float,4> x, y, z; };
static_assert(sizeof(CameraRows) == 48);
inline float Project(const std::array<float,4> &r, const TerrainVertex &v)
{
    return r[0]*v.x + r[1]*v.y + r[2]*v.z + r[3];
}
inline CameraRows FitCamera(const TerrainGeometry &g, float aspect, float yaw_degrees)
{
    if (g.vertices.empty() || !std::isfinite(aspect) || aspect <= 0 || !std::isfinite(yaw_degrees)) return {};
    const float yaw = yaw_degrees * 0.01745329252f;
    const float s = std::sin(yaw), c = std::cos(yaw);
    constexpr float pitch_sin = 0.573576436f, pitch_cos = 0.819152044f;
    // Camera forward is downward; camera up is perpendicular to forward and right.
    CameraRows rows{{c,-s,0,0}, {s*pitch_sin,c*pitch_sin,pitch_cos,0},
        {s*pitch_cos,c*pitch_cos,-pitch_sin,0}};
    auto bounds = [&](const std::array<float,4> &row) {
        float lo = std::numeric_limits<float>::max(), hi = -lo;
        for (const auto &v : g.vertices) { const float d = Project(row,v); lo = std::min(lo,d); hi = std::max(hi,d); }
        return std::array<float,2>{lo,hi};
    };
    const auto bx = bounds(rows.x), by = bounds(rows.y), bz = bounds(rows.z);
    const float half_y = std::max({(by[1]-by[0])*0.55f, (bx[1]-bx[0])*0.55f/aspect, 1.0f});
    auto scale = [](std::array<float,4> &row, float factor, float offset) {
        for (unsigned i=0; i<3; ++i) row[i] *= factor;
        row[3] = offset;
    };
    const float fx = 1/(half_y*aspect), fy = 1/half_y;
    const float fz = 0.9f/std::max(bz[1]-bz[0],1.0f);
    scale(rows.x,fx,-(bx[0]+bx[1])*0.5f*fx);
    scale(rows.y,fy,-(by[0]+by[1])*0.5f*fy);
    scale(rows.z,fz,0.05f-bz[0]*fz);
    return rows;
}
} // namespace open3d
