// Read the on-disk PE, never load or run the game. Only the report is written.
#include "common/sha256.h"

#include <windows.h>
#include <commdlg.h>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

const wchar_t* tr(const wchar_t* ru, const wchar_t* en) {
  return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN ? ru : en;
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

bool describe_exe(const Bytes& data, std::ostream& out) {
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
  out << "TMNT2-Check " CHECK_VERSION "\r\nTMNT2.exe Size=" << data.size() << " SHA256=" << to_hex(hash, 32)
      << "\r\nPE32 ImageBase=0x" << std::hex << nt.OptionalHeader.ImageBase
      << " EntryRVA=0x" << nt.OptionalHeader.AddressOfEntryPoint << " Timestamp=0x" << nt.FileHeader.TimeDateStamp
      << std::dec << "\r\nSections=" << nt.FileHeader.NumberOfSections << "\r\n";

  // Hash raw section bytes, including file padding, just like the PowerShell check in issue #1.
  size_t offset = pe + offsetof(IMAGE_NT_HEADERS32, OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
  for (unsigned i = 0; i < nt.FileHeader.NumberOfSections; ++i, offset += sizeof(IMAGE_SECTION_HEADER)) {
    IMAGE_SECTION_HEADER sec{};
    if (!read_at(data, offset, sec)) return false;
    const size_t start = sec.PointerToRawData, size = sec.SizeOfRawData;
    if (start > data.size() || size > data.size() - start) return false;
    for (const char* name : {".text", ".rdata", ".data"}) {
      if (std::strncmp(reinterpret_cast<const char*>(sec.Name), name, sizeof(sec.Name)) != 0) continue;
      if (!sha256_bytes(data.data() + start, size, hash)) return false;
      out << name << " RVA=0x" << std::hex << sec.VirtualAddress << " Offset=0x" << start << std::dec
          << " Size=" << size << " VirtualSize=" << sec.Misc.VirtualSize << " SHA256=" << to_hex(hash, 32) << "\r\n";
    }
  }
  return true;
}

void describe_dat(const fs::path& dir, std::ostream& out) {
  out << "\r\nTMNT*.DAT (bytes)\r\n";
  WIN32_FIND_DATAW f{};
  HANDLE find = FindFirstFileW((dir / L"TMNT*.DAT").c_str(), &f);
  if (find == INVALID_HANDLE_VALUE) {
    out << (GetLastError() == ERROR_FILE_NOT_FOUND ? "(none)" : "(unavailable)") << "\r\n";
    return;
  }
  std::vector<std::string> files;
  do {
    // Limit the report to simple game archive names. Do not open DAT files or include saves.
    const std::wstring name = f.cFileName;
    if ((f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || name.size() < 8 ||
        _wcsnicmp(name.c_str(), L"TMNT", 4) || !_wcsnicmp(name.c_str(), L"TMNTSAVE", 8) ||
        _wcsicmp(name.c_str() + name.size() - 4, L".DAT") ||
        name.find_first_not_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-", 4) != name.size() - 4)
      continue;
    const uint64_t size = (uint64_t(f.nFileSizeHigh) << 32) | f.nFileSizeLow;
    files.emplace_back(fs::path(name).u8string() + " " + std::to_string(size));
  } while (FindNextFileW(find, &f));
  const bool complete = GetLastError() == ERROR_NO_MORE_FILES;
  FindClose(find);
  std::sort(files.begin(), files.end());
  for (const auto& file : files) out << file << "\r\n";
  if (!complete) out << "(incomplete)\r\n";
  else if (files.empty()) out << "(none)\r\n";
}

bool save_report(const fs::path& dir, const std::string& report, fs::path& saved) {
  // A repeated double click must not overwrite an existing report or follow a link to another file.
  for (int i = 1; i <= 999; ++i) {
    auto suffix = i == 1 ? L"" : L"-" + std::to_wstring(i);
    saved = dir / (L"TMNT2-Check" + suffix + L".txt");
    HANDLE file = CreateFileW(saved.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
      if (GetLastError() == ERROR_FILE_EXISTS) continue;
      return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(file, report.data(), static_cast<DWORD>(report.size()), &written, nullptr) &&
              written == report.size();
    return CloseHandle(file) && ok;
  }
  return false;
}

int run(bool quiet) {
  auto fail = [quiet](const wchar_t* ru, const wchar_t* en) {
    if (!quiet) MessageBoxW(nullptr, tr(ru, en), L"TMNT2-Check", MB_ICONERROR);
    return 1;
  };

  wchar_t path[32768]{};
  const DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
  if (!length || length >= ARRAYSIZE(path))
    return fail(L"Не удалось определить папку утилиты.", L"Could not locate the utility folder.");
  const fs::path dir = fs::path(path).parent_path();
  fs::path exe = dir / L"TMNT2.exe";
  if (!quiet && GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) {
    path[0] = 0;
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.lpstrTitle = tr(L"Выберите оригинальный TMNT2.exe в папке игры", L"Select the original TMNT2.exe in the game folder");
    dialog.lpstrFilter = L"TMNT2.exe\0TMNT2.exe\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = ARRAYSIZE(path);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_DONTADDTORECENT;
    if (!GetOpenFileNameW(&dialog)) {
      if (!CommDlgExtendedError()) return 2;
      return fail(L"Положите утилиту рядом с TMNT2.exe и повторите.", L"Place this utility next to TMNT2.exe and try again.");
    }
    exe = path;
  }

  Bytes data;
  std::ostringstream report;
  if (_wcsicmp(exe.filename().c_str(), L"TMNT2.exe") || !read_game(exe, data) || !describe_exe(data, report))
    return fail(L"Не удалось прочитать TMNT2.exe. Выберите исходный файл игры для Windows.",
                L"Could not read TMNT2.exe. Select the original Windows game executable.");
  describe_dat(exe.parent_path(), report);
  fs::path saved;
  if (!save_report(dir, report.str(), saved))
    return fail(L"Не удалось записать отчёт. Перенесите утилиту в «Загрузки» и запустите снова.",
                L"Could not save the report. Move this utility to Downloads and run it again.");
  if (!quiet) {
    std::wstring message = tr(L"Отчёт сохранён рядом с утилитой.\n\n", L"Report saved next to this utility.\n\n");
    message += saved.native();
    message += tr(L"\n\nПроверьте отчёт и прикрепите только этот TXT к ответу на GitHub. Ничего не отправлено автоматически.",
                  L"\n\nReview and attach only this TXT to your GitHub reply. Nothing was sent automatically.");
    MessageBoxW(nullptr, message.c_str(), L"TMNT2-Check", MB_OK);
  }
  return 0;
}
}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
  SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
  return run(wcscmp(args, L"--quiet") == 0);
}
