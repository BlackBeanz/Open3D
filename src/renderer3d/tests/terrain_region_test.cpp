/* Open3D terrain prototype tests; GNU GPL-2.0-only. */
#include "../terrain_region.h"
#include <cassert>
#include <iostream>
int main()
{
    auto sample = [](unsigned x, unsigned y) { return (x+y)%32; };
    const auto region = open3d::CaptureRegion(256,128,sample);
    assert(region.x == 95 && region.y == 31 && region.width == 64 && region.height == 64);
    assert(region.heights.size() == 65*65);
    auto g = open3d::BuildRegion(region);
    assert(g.vertices.size() == 16384 && g.indices.size() == 24576);
    assert(g.vertices[0].z == sample(95,31)*8);
    for (auto index:g.indices) assert(index < g.vertices.size());
    for (float aspect : {0.5f, 1.0f, 2.0f}) for (float yaw : {0.f,45.f,90.f,180.f,270.f}) {
        auto camera = open3d::FitCamera(g,aspect,yaw);
        for (const auto &v:g.vertices) {
            assert(std::abs(open3d::Project(camera.x,v)) < 1);
            assert(std::abs(open3d::Project(camera.y,v)) < 1);
            const float z = open3d::Project(camera.z,v);
            assert(z >= 0 && z <= 1);
        }
        assert(camera.z[2] < 0);
    }
    auto small = open3d::CaptureRegion(3,2,[](unsigned x,unsigned y) { assert(x<3 && y<2); return 0; });
    assert(open3d::BuildRegion(small).indices.size() == 12);
    assert(open3d::CaptureRegion(0,0,sample).heights.empty());
    small.heights.pop_back();
    assert(open3d::BuildRegion(small).indices.empty());
    std::cout << "Region bounds, buffers, 15 camera configurations, invalid snapshots passed\n";
}
