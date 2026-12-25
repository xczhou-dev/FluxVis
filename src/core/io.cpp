#include "fluxvis/io.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#include <sys/stat.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace fluxvis {
namespace io {

namespace {

[[noreturn]] void fail(const std::string& msg) {
    throw std::runtime_error(msg);
}

std::size_t checked_mul_size(std::size_t a, std::size_t b, const char* context) {
    if (a != 0 && b > std::numeric_limits<std::size_t>::max() / a) {
        fail(std::string("Integer overflow while computing size for ") + context);
    }
    return a * b;
}

constexpr std::size_t kMaxVolumePoints = 512ULL * 1024ULL * 1024ULL;

bool is_safe_relative_path(const std::string& rel) {
    if (rel.empty()) return false;
    if (rel[0] == '/' || rel[0] == '\\') return false;
    if (rel.size() >= 2 && rel[1] == ':') return false;
    std::size_t start = 0;
    while (start <= rel.size()) {
        const std::size_t sep = rel.find_first_of("/\\", start);
        const std::size_t len = (sep == std::string::npos) ? (rel.size() - start) : (sep - start);
        if (rel.substr(start, len) == "..") return false;
        if (sep == std::string::npos) break;
        start = sep + 1;
    }
    return true;
}

std::string read_text_file(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) fail("Cannot open file: " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string extension_of(const std::string& path) {
    const std::size_t p = path.find_last_of('.');
    if (p == std::string::npos) return "";
    std::string ext = path.substr(p);
    for (std::size_t i = 0; i < ext.size(); ++i) {
        ext[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(ext[i])));
    }
    return ext;
}

std::string xml_attr(const std::string& tag, const std::string& name) {
    const std::string needle = name + "=\"";
    const std::size_t p = tag.find(needle);
    if (p == std::string::npos) return "";
    const std::size_t a = p + needle.size();
    const std::size_t b = tag.find('"', a);
    if (b == std::string::npos) return "";
    return tag.substr(a, b - a);
}

std::vector<double> parse_doubles(const std::string& s) {
    std::istringstream is(s);
    std::vector<double> out;
    double v = 0.0;
    while (is >> v) out.push_back(v);
    return out;
}

std::vector<long long> parse_ints(const std::string& s) {
    std::istringstream is(s);
    std::vector<long long> out;
    long long v = 0;
    while (is >> v) out.push_back(v);
    return out;
}

int base64_value(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

std::vector<unsigned char> base64_decode(const std::string& text) {
    std::vector<unsigned char> out;
    std::uint32_t val = 0;
    int bits = -8;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (std::isspace(c)) continue;
        if (c == '=') break;
        const int x = base64_value(c);
        if (x < 0) continue;
        val = (val << 6) | static_cast<std::uint32_t>(x);
        bits += 6;
        if (bits >= 0) {
            out.push_back(static_cast<unsigned char>((val >> static_cast<unsigned int>(bits)) & 0xffu));
            bits -= 8;
        }
    }
    return out;
}

const char* kBase64Alphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string base64_encode(const unsigned char* data, std::size_t n) {
    std::string out;
    out.reserve(((n + 2) / 3) * 4);
    std::size_t i = 0;
    while (i + 3 <= n) {
        const unsigned int v =
            (static_cast<unsigned int>(data[i]) << 16) |
            (static_cast<unsigned int>(data[i + 1]) << 8) |
            static_cast<unsigned int>(data[i + 2]);
        out.push_back(kBase64Alphabet[(v >> 18) & 63]);
        out.push_back(kBase64Alphabet[(v >> 12) & 63]);
        out.push_back(kBase64Alphabet[(v >> 6) & 63]);
        out.push_back(kBase64Alphabet[v & 63]);
        i += 3;
    }
    if (i < n) {
        unsigned int v = static_cast<unsigned int>(data[i]) << 16;
        out.push_back(kBase64Alphabet[(v >> 18) & 63]);
        if (i + 1 < n) {
            v |= static_cast<unsigned int>(data[i + 1]) << 8;
            out.push_back(kBase64Alphabet[(v >> 12) & 63]);
            out.push_back(kBase64Alphabet[(v >> 6) & 63]);
            out.push_back('=');
        } else {
            out.push_back(kBase64Alphabet[(v >> 12) & 63]);
            out.push_back('=');
            out.push_back('=');
        }
    }
    return out;
}

std::uint64_t read_u64_le(const unsigned char* p) {
    std::uint64_t v = 0;
    for (unsigned int i = 0; i < 8; ++i) {
        v |= static_cast<std::uint64_t>(p[i]) << (8u * i);
    }
    return v;
}

void append_u64_le(std::vector<unsigned char>& v, std::uint64_t x) {
    for (unsigned int i = 0; i < 8; ++i) {
        v.push_back(static_cast<unsigned char>((x >> (8u * i)) & 0xffu));
    }
}

std::string xml_escape(const std::string& s) {
    std::ostringstream os;
    for (std::size_t i = 0; i < s.size(); ++i) {
        switch (s[i]) {
            case '&': os << "&amp;"; break;
            case '<': os << "&lt;"; break;
            case '>': os << "&gt;"; break;
            case '"': os << "&quot;"; break;
            case '\'': os << "&apos;"; break;
            default: os << s[i]; break;
        }
    }
    return os.str();
}

std::uint32_t crc32(const unsigned char* data, std::size_t n) {
    std::uint32_t c = 0xffffffffu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= data[i];
        for (int k = 0; k < 8; ++k) {
            c = (c & 1u) ? (0xedb88320u ^ (c >> 1)) : (c >> 1);
        }
    }
    return c ^ 0xffffffffu;
}

std::uint32_t adler32(const unsigned char* data, std::size_t n) {
    const std::uint32_t mod = 65521u;
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (std::size_t i = 0; i < n; ++i) {
        a = (a + data[i]) % mod;
        b = (b + a) % mod;
    }
    return (b << 16) | a;
}

void append_be32(std::vector<unsigned char>& out, std::uint32_t v) {
    out.push_back(static_cast<unsigned char>((v >> 24) & 255));
    out.push_back(static_cast<unsigned char>((v >> 16) & 255));
    out.push_back(static_cast<unsigned char>((v >> 8) & 255));
    out.push_back(static_cast<unsigned char>(v & 255));
}

void png_chunk(
    std::vector<unsigned char>& out,
    const char type[4],
    const std::vector<unsigned char>& data) {
    append_be32(out, static_cast<std::uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    append_be32(out, crc32(out.data() + start, out.size() - start));
}

std::vector<unsigned char> zlib_store(const std::vector<unsigned char>& raw) {
    std::vector<unsigned char> z;
    z.reserve(raw.size() + raw.size() / 65535 * 5 + 16);
    z.push_back(0x78);
    z.push_back(0x01);
    std::size_t pos = 0;
    while (pos < raw.size()) {
        const std::size_t len = std::min<std::size_t>(65535, raw.size() - pos);
        const bool is_final = (pos + len == raw.size());
        z.push_back(is_final ? 0x01 : 0x00);
        const std::uint16_t l = static_cast<std::uint16_t>(len);
        const std::uint16_t nl = static_cast<std::uint16_t>(~l);
        z.push_back(static_cast<unsigned char>(l & 255));
        z.push_back(static_cast<unsigned char>((l >> 8) & 255));
        z.push_back(static_cast<unsigned char>(nl & 255));
        z.push_back(static_cast<unsigned char>((nl >> 8) & 255));
        z.insert(
            z.end(),
            raw.begin() + static_cast<std::ptrdiff_t>(pos),
            raw.begin() + static_cast<std::ptrdiff_t>(pos + len));
        pos += len;
    }
    append_be32(z, adler32(raw.data(), raw.size()));
    return z;
}

Volume read_vti(const std::string& path) {
    const std::string xml = read_text_file(path);
    const std::size_t image_pos = xml.find("<ImageData");
    if (image_pos == std::string::npos) fail("Not a VTK ImageData file: " + path);
    const std::size_t image_end = xml.find('>', image_pos);
    if (image_end == std::string::npos) fail("Malformed ImageData tag: " + path);
    const std::string image_tag = xml.substr(image_pos, image_end - image_pos + 1);

    const std::size_t piece_pos = xml.find("<Piece", image_end);
    if (piece_pos == std::string::npos) fail("VTI Piece tag missing: " + path);
    const std::size_t piece_end = xml.find('>', piece_pos);
    if (piece_end == std::string::npos) fail("Malformed VTI Piece tag: " + path);
    const std::string piece_tag = xml.substr(piece_pos, piece_end - piece_pos + 1);

    const std::vector<long long> whole = parse_ints(xml_attr(image_tag, "WholeExtent"));
    const std::vector<long long> piece = parse_ints(xml_attr(piece_tag, "Extent"));
    if (whole.size() != 6 || piece.size() != 6) fail("VTI extent missing or invalid: " + path);
    if (piece[1] < piece[0] || piece[3] < piece[2] || piece[5] < piece[4]) {
        fail("VTI piece extent is inverted or negative: " + path);
    }

    std::vector<double> origin = parse_doubles(xml_attr(image_tag, "Origin"));
    std::vector<double> spacing = parse_doubles(xml_attr(image_tag, "Spacing"));
    if (origin.size() != 3) origin.assign(3, 0.0);
    if (spacing.size() != 3) spacing.assign(3, 1.0);

    const std::size_t data_pos = xml.find("<DataArray", piece_end);
    if (data_pos == std::string::npos) fail("VTI DataArray missing: " + path);
    const std::size_t data_tag_end = xml.find('>', data_pos);
    const std::size_t data_end = xml.find("</DataArray>", data_tag_end);
    if (data_tag_end == std::string::npos || data_end == std::string::npos) {
        fail("Malformed VTI DataArray: " + path);
    }
    const std::string data_tag = xml.substr(data_pos, data_tag_end - data_pos + 1);
    const std::string type = xml_attr(data_tag, "type");
    const std::string name = xml_attr(data_tag, "Name");
    if (xml_attr(data_tag, "format") != "binary") {
        fail("Only inline binary VTI DataArray is supported");
    }

    const std::vector<unsigned char> decoded =
        base64_decode(xml.substr(data_tag_end + 1, data_end - data_tag_end - 1));
    if (decoded.size() < 8) fail("VTI binary payload too small: " + path);
    const std::uint64_t payload_bytes = read_u64_le(decoded.data());
    if (payload_bytes > decoded.size() - 8) fail("VTI payload length mismatch: " + path);

    const std::size_t nx = static_cast<std::size_t>(piece[1] - piece[0] + 1);
    const std::size_t ny = static_cast<std::size_t>(piece[3] - piece[2] + 1);
    const std::size_t nz = static_cast<std::size_t>(piece[5] - piece[4] + 1);
    const std::size_t count =
        checked_mul_size(checked_mul_size(nx, ny, "VTI nx*ny"), nz, "VTI nx*ny*nz");
    if (count == 0 || count > kMaxVolumePoints) {
        fail("VTI point count exceeds safe limit: " + path);
    }

    Volume out;
    out.nx = nx;
    out.ny = ny;
    out.nz = nz;
    out.origin = {{
        origin[0] + static_cast<double>(piece[0]) * spacing[0],
        origin[1] + static_cast<double>(piece[2]) * spacing[1],
        origin[2] + static_cast<double>(piece[4]) * spacing[2]}};
    out.spacing = {{spacing[0], spacing[1], spacing[2]}};
    out.scalar_name = name.empty() ? "scalar" : name;
    out.values.resize(count);

    const unsigned char* payload = decoded.data() + 8;
    if (type == "Float32") {
        if (payload_bytes < count * sizeof(float)) fail("VTI Float32 payload too short");
        std::memcpy(out.values.data(), payload, count * sizeof(float));
    } else if (type == "Float64") {
        if (payload_bytes < count * sizeof(double)) fail("VTI Float64 payload too short");
        for (std::size_t i = 0; i < count; ++i) {
            double d = 0.0;
            std::memcpy(&d, payload + i * sizeof(double), sizeof(double));
            out.values[i] = static_cast<float>(d);
        }
    } else {
        fail("Unsupported VTI scalar type: " + type);
    }
    return out;
}

Volume read_pvti(const std::string& path) {
    const std::string xml = read_text_file(path);
    const std::size_t pimage_pos = xml.find("<PImageData");
    if (pimage_pos == std::string::npos) fail("Not a VTK PImageData file: " + path);
    const std::size_t pimage_end = xml.find('>', pimage_pos);
    const std::string tag = xml.substr(pimage_pos, pimage_end - pimage_pos + 1);

    const std::vector<long long> whole = parse_ints(xml_attr(tag, "WholeExtent"));
    if (whole.size() != 6 || whole[1] < whole[0] || whole[3] < whole[2] || whole[5] < whole[4]) {
        fail("PVTI WholeExtent missing or invalid: " + path);
    }
    std::vector<double> origin = parse_doubles(xml_attr(tag, "Origin"));
    std::vector<double> spacing = parse_doubles(xml_attr(tag, "Spacing"));
    if (origin.size() != 3) origin.assign(3, 0.0);
    if (spacing.size() != 3) spacing.assign(3, 1.0);

    const std::size_t nx = static_cast<std::size_t>(whole[1] - whole[0] + 1);
    const std::size_t ny = static_cast<std::size_t>(whole[3] - whole[2] + 1);
    const std::size_t nz = static_cast<std::size_t>(whole[5] - whole[4] + 1);
    const std::size_t total_points =
        checked_mul_size(checked_mul_size(nx, ny, "PVTI nx*ny"), nz, "PVTI nx*ny*nz");
    if (total_points == 0 || total_points > kMaxVolumePoints) {
        fail("PVTI point count exceeds safe limit: " + path);
    }

    Volume out;
    out.nx = nx;
    out.ny = ny;
    out.nz = nz;
    out.origin = {{origin[0], origin[1], origin[2]}};
    out.spacing = {{spacing[0], spacing[1], spacing[2]}};
    out.values.assign(total_points, 0.0f);
    std::vector<unsigned char> filled(total_points, 0);

    const std::string base = parent_dir(path);
    std::size_t pos = pimage_end;
    bool any = false;
    while (true) {
        pos = xml.find("<Piece", pos);
        if (pos == std::string::npos) break;
        const std::size_t end = xml.find('>', pos);
        if (end == std::string::npos) break;
        const std::string ptag = xml.substr(pos, end - pos + 1);
        const std::string source = xml_attr(ptag, "Source");
        const std::vector<long long> ext = parse_ints(xml_attr(ptag, "Extent"));
        pos = end + 1;
        if (source.empty() || ext.size() != 6) continue;
        if (!is_safe_relative_path(source)) fail("Unsafe PVTI piece path: " + source);
        if (ext[0] < whole[0] || ext[1] > whole[1] || ext[0] > ext[1] ||
            ext[2] < whole[2] || ext[3] > whole[3] || ext[2] > ext[3] ||
            ext[4] < whole[4] || ext[5] > whole[5] || ext[4] > ext[5]) {
            fail("PVTI piece extent out of bounds");
        }

        Volume piece = read_vti(join_path(base, source));
        if (piece.nx != static_cast<std::size_t>(ext[1] - ext[0] + 1) ||
            piece.ny != static_cast<std::size_t>(ext[3] - ext[2] + 1) ||
            piece.nz != static_cast<std::size_t>(ext[5] - ext[4] + 1)) {
            fail("PVTI piece dimensions mismatch declared extent");
        }
        out.scalar_name = piece.scalar_name;
        for (std::size_t z = 0; z < piece.nz; ++z) {
            const std::size_t gz = static_cast<std::size_t>(ext[4] - whole[4]) + z;
            for (std::size_t y = 0; y < piece.ny; ++y) {
                const std::size_t gy = static_cast<std::size_t>(ext[2] - whole[2]) + y;
                for (std::size_t x = 0; x < piece.nx; ++x) {
                    const std::size_t gx = static_cast<std::size_t>(ext[0] - whole[0]) + x;
                    const std::size_t dst = (gz * ny + gy) * nx + gx;
                    const std::size_t src = (z * piece.ny + y) * piece.nx + x;
                    if (!filled[dst]) {
                        out.values[dst] = piece.values[src];
                        filled[dst] = 1;
                    }
                }
            }
        }
        any = true;
    }
    if (!any) fail("PVTI contains no readable pieces: " + path);
    return out;
}

}  // namespace

std::string parent_dir(const std::string& path) {
    const std::size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) return ".";
    if (pos == 0) return "/";
#ifdef _WIN32
    if (pos == 2 && path[1] == ':') return path.substr(0, 3);
#endif
    return path.substr(0, pos);
}

std::string base_name(const std::string& path) {
    const std::size_t pos = path.find_last_of("/\\");
    return pos == std::string::npos ? path : path.substr(pos + 1);
}

std::string join_path(const std::string& lhs, const std::string& rhs) {
    if (lhs.empty() || lhs == ".") return rhs;
    const char last = lhs[lhs.size() - 1];
    if (last == '/' || last == '\\') return lhs + rhs;
    return lhs + "/" + rhs;
}

bool file_exists(const std::string& path) {
#ifdef _WIN32
    struct _stat st;
    return ::_stat(path.c_str(), &st) == 0;
#else
    struct stat st;
    return ::stat(path.c_str(), &st) == 0;
#endif
}

bool directory_exists(const std::string& path) {
#ifdef _WIN32
    struct _stat st;
    return ::_stat(path.c_str(), &st) == 0 && ((st.st_mode & _S_IFDIR) != 0);
#else
    struct stat st;
    return ::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

void ensure_directory(const std::string& path) {
    if (path.empty() || path == "." || path == "/") return;
#ifdef _WIN32
    if (path.size() == 2 && path[1] == ':') return;
    if (path.size() == 3 && path[1] == ':' && (path[2] == '/' || path[2] == '\\')) return;
#endif
    if (directory_exists(path)) return;
    const std::string parent = parent_dir(path);
    if (parent != path) ensure_directory(parent);
#ifdef _WIN32
    if (::_mkdir(path.c_str()) != 0 && !directory_exists(path)) {
        fail("Cannot create directory: " + path);
    }
#else
    if (::mkdir(path.c_str(), 0755) != 0 && !directory_exists(path)) {
        fail("Cannot create directory: " + path);
    }
#endif
}

Volume load_volume(const std::string& path) {
    const std::string ext = extension_of(path);
    if (ext == ".vti") return read_vti(path);
    if (ext == ".pvti") return read_pvti(path);
    fail("fluxvis::io::load_volume supports .vti and .pvti; got: " + ext);
}

void save_volume_vti(const std::string& path, const Volume& volume) {
    if (extension_of(path) != ".vti") fail("save_volume_vti expects a .vti path");
    if (volume.empty()) fail("Cannot write empty volume");

    std::vector<unsigned char> payload;
    payload.reserve(8 + volume.values.size() * sizeof(float));
    append_u64_le(payload, static_cast<std::uint64_t>(volume.values.size() * sizeof(float)));
    const unsigned char* raw = reinterpret_cast<const unsigned char*>(volume.values.data());
    payload.insert(payload.end(), raw, raw + volume.values.size() * sizeof(float));

    const std::string encoded = base64_encode(payload.data(), payload.size());
    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) fail("Cannot create VTI file: " + path);

    out << std::setprecision(17)
        << "<?xml version=\"1.0\"?>\n"
        << "<VTKFile type=\"ImageData\" version=\"1.0\" byte_order=\"LittleEndian\" header_type=\"UInt64\">\n"
        << "  <ImageData WholeExtent=\"0 " << (volume.nx - 1)
        << " 0 " << (volume.ny - 1)
        << " 0 " << (volume.nz - 1)
        << "\" Origin=\"" << volume.origin[0] << " " << volume.origin[1] << " " << volume.origin[2]
        << "\" Spacing=\"" << volume.spacing[0] << " " << volume.spacing[1] << " " << volume.spacing[2] << "\">\n"
        << "    <Piece Extent=\"0 " << (volume.nx - 1)
        << " 0 " << (volume.ny - 1)
        << " 0 " << (volume.nz - 1) << "\">\n"
        << "      <PointData Scalars=\"" << xml_escape(volume.scalar_name) << "\">\n"
        << "        <DataArray type=\"Float32\" Name=\"" << xml_escape(volume.scalar_name)
        << "\" NumberOfComponents=\"1\" format=\"binary\">\n"
        << "          " << encoded << "\n"
        << "        </DataArray>\n"
        << "      </PointData>\n"
        << "      <CellData/>\n"
        << "    </Piece>\n"
        << "  </ImageData>\n"
        << "</VTKFile>\n";
    if (!out) fail("Failed writing VTI file: " + path);
}

void save_mesh_obj(const std::string& path, const SurfaceMesh& mesh) {
    if (extension_of(path) != ".obj") fail("save_mesh_obj expects a .obj path");
    std::ofstream out(path.c_str());
    if (!out) fail("Cannot create OBJ file: " + path);
    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        out << "v " << mesh.vertices[i].x << " " << mesh.vertices[i].y << " " << mesh.vertices[i].z << "\n";
    }
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        out << "f " << (mesh.triangles[i].a + 1) << " " << (mesh.triangles[i].b + 1) << " " << (mesh.triangles[i].c + 1) << "\n";
    }
    if (!out) fail("Failed writing OBJ file: " + path);
}

void write_png(const std::string& path, const FrameBuffer& frame) {
    if (frame.width <= 0 || frame.height <= 0 ||
        frame.rgb.size() !=
            static_cast<std::size_t>(frame.width) * static_cast<std::size_t>(frame.height) * 3) {
        fail("Invalid framebuffer for PNG output");
    }

    const std::size_t row_bytes = static_cast<std::size_t>(frame.width) * 3;
    std::vector<unsigned char> raw;
    raw.reserve(static_cast<std::size_t>(frame.height) * (1 + row_bytes));
    for (int y = 0; y < frame.height; ++y) {
        raw.push_back(0);
        const std::size_t offset = static_cast<std::size_t>(y) * row_bytes;
        raw.insert(
            raw.end(),
            frame.rgb.begin() + static_cast<std::ptrdiff_t>(offset),
            frame.rgb.begin() + static_cast<std::ptrdiff_t>(offset + row_bytes));
    }

    std::vector<unsigned char> png;
    const unsigned char sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    png.insert(png.end(), sig, sig + 8);

    std::vector<unsigned char> ihdr;
    append_be32(ihdr, static_cast<std::uint32_t>(frame.width));
    append_be32(ihdr, static_cast<std::uint32_t>(frame.height));
    ihdr.push_back(8);
    ihdr.push_back(2);
    ihdr.push_back(0);
    ihdr.push_back(0);
    ihdr.push_back(0);
    png_chunk(png, "IHDR", ihdr);

    png_chunk(png, "IDAT", zlib_store(raw));
    png_chunk(png, "IEND", std::vector<unsigned char>());

    std::ofstream out(path.c_str(), std::ios::binary);
    if (!out) fail("Cannot create PNG file: " + path);
    out.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    if (!out) fail("Failed writing PNG file: " + path);
}

}  // namespace io
}  // namespace fluxvis
