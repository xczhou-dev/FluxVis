#include "fluxvis/fluxvis.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void expect(bool cond, const std::string& msg) {
    if (!cond) throw std::runtime_error("TEST FAILED: " + msg);
}

}  // namespace

int main() {
    try {
        fluxvis::Volume vol;
        vol.nx = 8;
        vol.ny = 8;
        vol.nz = 8;
        vol.scalar_name = "temperature";
        vol.values.resize(vol.point_count());
        for (std::size_t i = 0; i < vol.values.size(); ++i) {
            vol.values[i] = static_cast<float>(i) * 0.01f;
        }

        fluxvis::io::ensure_directory("fluxvis_test_artifacts");
        const std::string vti_path = "fluxvis_test_artifacts/basic.vti";
        fluxvis::io::save_volume_vti(vti_path, vol);

        const fluxvis::Volume loaded = fluxvis::io::load_volume(vti_path);
        expect(loaded.nx == 8 && loaded.ny == 8 && loaded.nz == 8, "VTI dimensions roundtrip");
        expect(std::fabs(loaded.values[42] - vol.values[42]) < 1e-6f, "VTI scalar roundtrip");

        fluxvis::FrameBuffer fb;
        fb.width = 64;
        fb.height = 64;
        fb.rgb.assign(64 * 64 * 3, 128);
        fb.depth.assign(64 * 64, 1.0f);
        const std::string png_path = "fluxvis_test_artifacts/basic.png";
        fluxvis::io::write_png(png_path, fb);
        expect(fluxvis::io::file_exists(png_path), "PNG output exists");

        std::cout << "FLUXVIS_V0_1_IO_TESTS_PASS\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        return 1;
    }
}
