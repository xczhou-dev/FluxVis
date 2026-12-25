#ifndef FLUXVIS_IO_HPP
#define FLUXVIS_IO_HPP

#include "fluxvis/types.hpp"

#include <string>

namespace fluxvis {
namespace io {

Volume load_volume(const std::string& path);
void save_volume_vti(const std::string& path, const Volume& volume);
void save_mesh_obj(const std::string& path, const SurfaceMesh& mesh);
void write_png(const std::string& path, const FrameBuffer& frame);

std::string parent_dir(const std::string& path);
std::string base_name(const std::string& path);
std::string join_path(const std::string& lhs, const std::string& rhs);
bool file_exists(const std::string& path);
bool directory_exists(const std::string& path);
void ensure_directory(const std::string& path);

}  // namespace io
}  // namespace fluxvis

#endif  // FLUXVIS_IO_HPP
