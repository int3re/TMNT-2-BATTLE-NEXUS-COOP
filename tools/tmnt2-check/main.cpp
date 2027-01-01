// Read the on-disk files only. Nothing is loaded into the game or sent anywhere.
#include "check.h"

#include <windows.h>
#include <commdlg.h>

#include <sstream>
#include <string>

namespace {
const wchar_t* tr(const wchar_t* ru, const wchar_t* en) {
  return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN ? ru : en;
}

bool save_report(const fs::path& dir, const std::string& report, fs::path& saved) {
  // A repeated double click must not overwrite an existing report or follow a link to another file.
  for (int i = 1; i <= 999; ++i) {
    auto suffix = i == 1 ? L"" : L"-" + std::to_wstring(i);
    saved = dir / (L"TMNT2-Check-" CHECK_VERSION + suffix + L".txt");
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

bool present(const fs::path& path) {
  DWORD attrs = GetFileAttributesW(path.c_str());
  return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

// Pick the archive itself so an empty directory cannot be mistaken for an installation.
bool pick(fs::path& path, const wchar_t* filter, const wchar_t* title) {
  wchar_t buffer[32768]{};
  OPENFILENAMEW dialog{sizeof(dialog)};
  dialog.lpstrTitle = title;
  dialog.lpstrFilter = filter;
  dialog.lpstrFile = buffer;
  dialog.nMaxFile = ARRAYSIZE(buffer);
  dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_DONTADDTORECENT;
  if (!GetOpenFileNameW(&dialog)) return false;
  path = buffer;
  return true;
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
  if (!quiet && !present(exe)) {
    if (!pick(exe, L"TMNT2.exe\0TMNT2.exe\0",
              tr(L"Выберите оригинальный TMNT2.exe", L"Select the original TMNT2.exe"))) {
      if (!CommDlgExtendedError()) return 2;
      return fail(L"Положите утилиту рядом с TMNT2.exe и повторите.", L"Place this utility next to TMNT2.exe and try again.");
    }
  }

  Build build{};
  std::ostringstream report;
  if (_wcsicmp(exe.filename().c_str(), L"TMNT2.exe") || !describe_exe(exe, build, report))
    return fail(L"Не удалось прочитать TMNT2.exe. Выберите исходный файл игры для Windows.",
                L"Could not read TMNT2.exe. Select the original Windows game executable.");

  auto game = exe.parent_path();
  if (!present(game / L"TMNT.DAT")) {
    if (present(dir / L"TMNT.DAT")) {
      game = dir;
    } else if (!quiet) {
      fs::path archive;
      if (pick(archive, L"TMNT.DAT\0TMNT.DAT\0",
               tr(L"Выберите TMNT.DAT в папке установленной игры", L"Select TMNT.DAT in the installed game folder"))) {
        if (_wcsicmp(archive.filename().c_str(), L"TMNT.DAT"))
          return fail(L"Нужен файл TMNT.DAT из папки игры.", L"Select TMNT.DAT from the game folder.");
        game = archive.parent_path();
      } else if (MessageBoxW(nullptr,
                 tr(L"TMNT.DAT не выбран. Сохранить неполный отчёт без проверки сетевых данных?",
                    L"No TMNT.DAT selected. Save an incomplete report without a network comparison?"),
                 L"TMNT2-Check", MB_YESNO | MB_DEFBUTTON2) != IDYES) {
        return 2;
      }
    }
  }

  const Archives archives = describe_resources(game, report);
  fs::path saved;
  if (!save_report(dir, report.str(), saved))
    return fail(L"Не удалось записать отчёт. Перенесите утилиту в «Загрузки» и запустите снова.",
                L"Could not save the report. Move this utility to Downloads and run it again.");
  if (!quiet) {
    std::wstring message;
    if (build == Build::EU)
      message = tr(L"Распознан оригинальный европейский EXE.\n", L"Original EU executable identified.\n");
    else if (build == Build::Reference)
      message = tr(L"Распознан EXE, который поддерживает мод 0.20.0.\n", L"Reference EXE for mod 0.20.0 identified.\n");
    else
      message = tr(L"У этой сборки другой хеш EXE.\n", L"Unrecognized EXE hash.\n");
    if (archives == Archives::Missing)
      message += tr(L"Нет данных TMNT.DAT. Повторите проверку, выбрав файл из папки установленной игры.",
                    L"TMNT.DAT unavailable. Try again with the archive from your game installation.");
    else if (archives == Archives::Partial)
      message += tr(L"Часть файлов не найдена или недоступна. Список есть в отчёте.",
                    L"Some game files are missing or unreadable. See the report for details.");
    else
      message += tr(L"Отпечаток игровых данных рассчитан.", L"Game data fingerprint calculated.");
    message += tr(L"\n\nОтчёт сохранён рядом с утилитой.\n", L"\n\nReport saved next to this utility.\n");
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
