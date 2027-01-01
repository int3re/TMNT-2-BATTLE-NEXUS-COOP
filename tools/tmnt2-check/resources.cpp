#include "check.h"
#include "common/sha256.h"
#include "mod/game.h"

#include <windows.h>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>
#include <vector>

namespace {
using Bytes = std::vector<uint8_t>;
constexpr char referenceResources[] = "1f9c7442eccdbffa6bcc997c5920c47d0e76dfa513f579f206f5a2cd38b2cebb";

std::string digest(const Bytes& data) {
  uint8_t hash[32];
  return sha256_bytes(data.data(), data.size(), hash) ? to_hex(hash, sizeof(hash)) : "";
}

bool read_part(std::ifstream& file, uint64_t size, uint64_t offset, size_t limit, Bytes& result) {
  const size_t count = static_cast<size_t>(std::min<uint64_t>(size - offset, limit));
  const size_t pos = result.size();
  result.resize(pos + count);
  file.seekg(static_cast<std::streamoff>(offset));
  return !!file.read(reinterpret_cast<char*>(result.data() + pos), static_cast<std::streamsize>(count));
}

bool regular_file(const fs::path& path) {
  DWORD attrs = GetFileAttributesW(path.c_str());
  return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

// Mirror the ordered inputs to fingerprint() in src/mod/netplay.cpp, version 0.20.0.
// Refuse to call incomplete input a match, even if a missing file would contribute zero there.
bool sample(const fs::path& dir, const char* name, Bytes& payload, std::ostream& out) {
  const fs::path path = dir / name;
  out << name << " ";
  if (!regular_file(path)) {
    out << "missing or unavailable\r\n";
    return false;
  }
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  const std::streamoff end = file.tellg();
  if (end <= 0) {
    out << (end == 0 ? "empty" : "read error") << "\r\n";
    return false;
  }
  const uint64_t size = static_cast<uint64_t>(end);
  out << size;
  for (int i = 0; i < 8; ++i) payload.push_back(static_cast<uint8_t>(size >> (8 * i)));

  Bytes bytes;
  bool ok = true;
  if (path.filename() == L"TMNT.DAT") {
    for (int i = 0; ok && i < 64; ++i) ok = read_part(file, size, size / 64 * i, 65536, bytes);
  } else if (path.filename() == L"TMNTE.DAT") {
    ok = read_part(file, size, 0, 1 << 20, bytes);
  }
  if (ok && !bytes.empty()) {
    const auto sha = digest(bytes);
    ok = !sha.empty();
    if (ok) out << " SampleSHA256=" << sha;
    payload.insert(payload.end(), bytes.begin(), bytes.end());
  }
  out << (ok ? "\r\n" : " read error\r\n");
  return ok;
}

// One-letter archive names do not identify the language selected by the player.
void languages(const fs::path& dir, std::ostream& out) {
  out << "\r\n[Language archives | full file up to 16 MiB]\r\n";
  bool found = false;
  for (char c = 'A'; c <= 'Z'; ++c) {
    const std::string name = std::string("TMNT") + c + ".DAT";
    const auto path = dir / name;
    if (!regular_file(path)) continue;
    found = true;
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::streamoff size = file.tellg();
    out << name << " ";
    if (size <= 0) {
      out << (size == 0 ? "empty" : "read error");
    } else if (size > (16 << 20)) {
      out << size << " hash skipped (size)";
    } else {
      Bytes bytes;
      const auto sha = read_part(file, size, 0, 16 << 20, bytes) ? digest(bytes) : "";
      out << size << (sha.empty() ? " read error" : " SHA256=" + sha);
    }
    out << "\r\n";
  }
  if (!found) out << "(none)\r\n";
}
constexpr const char* files[] = {
    "TMNT.DAT", "TMNTE.DAT", "TMNT2V00.DAT", "TMNT2V01.DAT", "TMNT2V02.DAT", "TMNT2V03.DAT",
    "TMNT2V04.DAT", "TMNT2V05.DAT", "SeData.bin", "TrSeData.bin"};

// Keep the 1.0 inventory for editions with additional archives. Never open these files.
void extras(const fs::path& dir, std::ostream& out) {
  WIN32_FIND_DATAW f{};
  HANDLE find = FindFirstFileW((dir / L"TMNT*.DAT").c_str(), &f);
  if (find == INVALID_HANDLE_VALUE) return;
  std::vector<std::string> rows;
  do {
    const std::wstring name = f.cFileName;
    if ((f.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
        name.size() < 8 || _wcsnicmp(name.c_str(), L"TMNT", 4) || !_wcsnicmp(name.c_str(), L"TMNTSAVE", 8) ||
        _wcsicmp(name.c_str() + name.size() - 4, L".DAT") ||
        name.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-", 4) != name.size() - 4)
      continue;
    const std::string file = fs::path(name).u8string();
    if (file.size() == 9 && std::isalpha(static_cast<unsigned char>(file[4]))) continue;
    if (std::any_of(std::begin(files), std::end(files), [&](const char* n) { return !_stricmp(n, file.c_str()); }))
      continue;
    const uint64_t size = (uint64_t(f.nFileSizeHigh) << 32) | f.nFileSizeLow;
    rows.push_back(file + " " + std::to_string(size));
  } while (FindNextFileW(find, &f));
  FindClose(find);
  if (rows.empty()) return;
  std::sort(rows.begin(), rows.end());
  out << "\r\n[Additional TMNT archives | sizes only]\r\n";
  for (const auto& row : rows) out << row << "\r\n";
}
}  // namespace

Archives describe_resources(const fs::path& dir, std::ostream& out) {
  std::ostringstream listing;
  Bytes payload;
  const bool haveArchive = sample(dir, files[0], payload, listing);
  bool complete = haveArchive;
  for (size_t i = 1; i < std::size(files); ++i)
    if (!sample(dir, files[i], payload, listing)) complete = false;
  std::string resources, comparison;
  if (complete) {
    resources = digest(payload);
    payload.insert(payload.begin(), game::kExeSha256, game::kExeSha256 + 32);
    comparison = digest(payload);
    complete = !resources.empty() && !comparison.empty();
  }
  out << "\r\n[Installed game | sizes in bytes]\r\nResources="
      << (complete ? "complete" : haveArchive ? "partial" : "TMNT.DAT missing or unreadable") << "\r\n"
      << listing.str();
  languages(dir, out);
  extras(dir, out);
  out << "\r\n[Network comparison | v0.20.0 sampling, not full file hashes]\r\n";
  if (complete) {
    out << "ResourcesSHA256=" << resources << "\r\n"
        << "ReferenceResources=" << (resources == referenceResources ? "match" : "different") << "\r\n"
        << "WithReferenceExeSHA256=" << comparison << "\r\n";
  } else {
    out << "Unavailable (incomplete inputs)\r\n";
  }
  return complete ? Archives::Complete : haveArchive ? Archives::Partial : Archives::Missing;
}
