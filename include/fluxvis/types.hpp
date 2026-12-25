#ifndef FLUXVIS_TYPES_HPP
#define FLUXVIS_TYPES_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fluxvis {

using Vec3 = std::array<double, 3>;
using ScalarRange = std::array<double, 2>;

struct Vertex {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float scalar = 0.0f;
};

struct Triangle {
    std::uint32_t a = 0;
    std::uint32_t b = 0;
    std::uint32_t c = 0;
};

struct Volume {
    std::size_t nx = 0;
    std::size_t ny = 0;
    std::size_t nz = 0;
    Vec3 origin{{0.0, 0.0, 0.0}};
    Vec3 spacing{{1.0, 1.0, 1.0}};
    std::string scalar_name = "scalar";
    std::vector<float> values;

    bool empty() const {
        return nx == 0 || ny == 0 || nz == 0 || values.empty();
    }

    std::size_t point_count() const {
        return nx * ny * nz;
    }
};

struct SurfaceMesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::string scalar_name = "scalar";

    bool empty() const { return triangles.empty(); }
};

struct Bounds {
    double xmin = 0.0;
    double xmax = 1.0;
    double ymin = 0.0;
    double ymax = 1.0;
    double zmin = 0.0;
    double zmax = 1.0;
};

struct FrameBuffer {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgb;
    std::vector<float> depth;

    bool valid() const {
        if (width <= 0 || height <= 0) return false;
        const std::size_t pixels =
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        return rgb.size() == pixels * 3 && depth.size() == pixels;
    }
};

}  // namespace fluxvis

#endif  // FLUXVIS_TYPES_HPP
