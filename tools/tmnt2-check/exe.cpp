// Compare samples at locations already used by the mod. Never load the target as code.
#include "check.h"
#include "common/sha256.h"
#include "mod/game.h"

#include <windows.h>
#include <array>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;
enum class Region { text, rdata, data, count };
constexpr int regionCount = static_cast<int>(Region::count);
constexpr const char* names[] = {".text", ".rdata", ".data"};
using Sections = std::array<IMAGE_SECTION_HEADER, regionCount>;
constexpr char euHash[] = "b827478461e1687f9404679211fc2d2d47bd7222aeb81a8554bd793575a89564";

struct Point {
  int region;
  const char* name;
  uintptr_t address;
  const char* digest;
};
constexpr Point points[] = {
#define SAMPLE(section, field, digest) {static_cast<int>(Region::section), #field, game::field, digest},
#include "reference.inc"
#undef SAMPLE
};

struct Counts {
  int same = 0, different = 0, unavailable = 0, memoryOnly = 0;
  void print(std::ostream& out, const char* name) const {
    out << name << " match=" << same << " different=" << different << " unavailable=" << unavailable
        << " memory-only=" << memoryOnly << "\r\n";
  }
};

bool compare(const Bytes& bytes, DWORD base, const Sections& sections, std::ostream& out) {
  constexpr size_t length = 32;
  Counts totals[regionCount]{};
  std::ostringstream details;
  for (const Point& point : points) {
    auto& count = totals[point.region];
    const auto& sec = sections[point.region];
    // Map the reference address through this file's section table. Never assume RVA == raw offset.
    const uint64_t start = uint64_t(base) + sec.VirtualAddress;
    const uint64_t delta = uint64_t(point.address) - start;
    if (point.address < start || delta >= sec.Misc.VirtualSize) {
      ++count.unavailable;
      details << "OUTSIDE " << point.name << "\r\n";
    } else if (!point.digest) {
      ++count.memoryOnly;
    } else if (delta + length > sec.Misc.VirtualSize || delta + length > sec.SizeOfRawData) {
      ++count.unavailable;
      details << "UNAVAILABLE " << point.name << "\r\n";
    } else {
      uint8_t hash[32];
      if (!sha256_bytes(bytes.data() + sec.PointerToRawData + static_cast<size_t>(delta), length, hash)) return false;
      if (to_hex(hash, sizeof(hash)) == point.digest) {
        ++count.same;
      } else {
        ++count.different;
        details << "DIFFERENT " << point.name << "\r\n";
      }
    }
  }
  out << "\r\n[tmnt2net 0.20.0 reference | 32-byte on-disk samples]\r\n";
  for (int i = 0; i < regionCount; ++i) totals[i].print(out, names[i]);
  out << details.str() << "Static comparison only. Runtime and multiplayer compatibility not tested.\r\n";
  return true;
}

bool read_game(const fs::path& path, Bytes& data) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  const std::streamoff size = in.tellg();
  if (size <= 0 || size > 64 * 1024 * 1024) return false;
  data.resize(static_cast<size_t>(size));
  in.seekg(0);
  return !!in.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(size));
}

template <typename T>
bool read_at(const Bytes& data, size_t offset, T& out) {
  if (offset > data.size() || sizeof(T) > data.size() - offset) return false;
  std::memcpy(&out, data.data() + offset, sizeof(T));
  return true;
}

}  // namespace

bool describe_exe(const fs::path& path, Build& build, std::ostream& out) {
  Bytes data;
  if (!read_game(path, data)) return false;
  IMAGE_DOS_HEADER dos{};
  if (!read_at(data, 0, dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < 0) return false;
  IMAGE_NT_HEADERS32 nt{};
  const auto pe = static_cast<size_t>(dos.e_lfanew);
  if (!read_at(data, pe, nt) || nt.Signature != IMAGE_NT_SIGNATURE ||
      nt.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
      nt.FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER32) ||
      !nt.FileHeader.NumberOfSections || nt.FileHeader.NumberOfSections > 96) return false;

  uint8_t hash[32];
  if (!sha256_bytes(data.data(), data.size(), hash)) return false;
  const auto digest = to_hex(hash, 32);
  build = digest == to_hex(game::kExeSha256, 32) ? Build::Reference : digest == euHash ? Build::EU : Build::Other;
  const char* label = build == Build::Reference ? "v0.20.0 reference" :
                      build == Build::EU ? "EU original (issue #1)" : "unrecognized";
  out << "TMNT2-Check " CHECK_VERSION "\r\nTMNT2.exe Size=" << data.size() << " SHA256=" << digest
      << "\r\nBuild=" << label
      << "\r\nPE32 ImageBase=0x" << std::hex << nt.OptionalHeader.ImageBase
      << " EntryRVA=0x" << nt.OptionalHeader.AddressOfEntryPoint << " Timestamp=0x" << nt.FileHeader.TimeDateStamp
      << std::dec << "\r\nSections=" << nt.FileHeader.NumberOfSections << "\r\n";

  // Hash raw section bytes, including file padding, just like the PowerShell check in issue #1.
  Sections sections{};
  bool seen[regionCount]{};
  size_t offset = pe + offsetof(IMAGE_NT_HEADERS32, OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
  for (unsigned i = 0; i < nt.FileHeader.NumberOfSections; ++i, offset += sizeof(IMAGE_SECTION_HEADER)) {
    IMAGE_SECTION_HEADER sec{};
    if (!read_at(data, offset, sec)) return false;
    const size_t start = sec.PointerToRawData, size = sec.SizeOfRawData;
    if (start > data.size() || size > data.size() - start) return false;
    for (int j = 0; j < regionCount; ++j) {
      const char* name = names[j];
      if (std::strncmp(reinterpret_cast<const char*>(sec.Name), name, sizeof(sec.Name)) != 0) continue;
      if (seen[j]) return false;
      seen[j] = true;
      sections[j] = sec;
      if (!sha256_bytes(data.data() + start, size, hash)) return false;
      out << name << " RVA=0x" << std::hex << sec.VirtualAddress << " Offset=0x" << start << std::dec
          << " Size=" << size << " VirtualSize=" << sec.Misc.VirtualSize << " SHA256=" << to_hex(hash, 32) << "\r\n";
    }
  }
  return compare(data, nt.OptionalHeader.ImageBase, sections, out);
}
