# TMNT2-Check

## Как получить отчёт

1. Сохраните `TMNT2-Check.exe` в «Загрузки» и запустите двойным щелчком.
2. Выберите оригинальный `TMNT2.exe` в папке установленной игры. Если он уже лежит рядом с утилитой, проверка начнётся автоматически.
3. Откройте `TMNT2-Check.txt` рядом с утилитой и проверьте содержимое. При повторном запуске у нового отчёта появится номер. Точное имя указано в последнем окне.
4. Прикрепите к сообщению на GitHub только полученный TXT. Саму игру и образ диска присылать не нужно.

Утилита для Windows читает EXE без запуска игры. В отчёте есть размер и SHA-256 файла,
параметры PE, адреса, размеры и SHA-256 секций `.text`, `.rdata` и `.data`, а также имена
и размеры игровых архивов `TMNT*.DAT`. Пути и сохранения исключены. Утилита ничего
не отправляет и не меняет файлы игры. Совместимость с модом проверяется отдельно.

## Getting a report

1. Save `TMNT2-Check.exe` to Downloads and double-click it.
2. Select the original `TMNT2.exe` in the installed game directory. If the two files are already side by side, the check starts automatically.
3. Review `TMNT2-Check.txt` next to the utility. Repeat runs add a number to the new report. The final dialog shows the exact filename.
4. Attach only that TXT file to your GitHub reply. Please keep the game and disc image private.

This Windows utility reads the EXE without running the game. It reports the file size and SHA-256,
PE metadata, locations, sizes and SHA-256 hashes of the `.text`, `.rdata` and `.data` sections,
and the names and sizes of game archives matching `TMNT*.DAT`. It omits paths and saves.
It sends nothing and leaves the game unchanged. Mod compatibility needs separate testing.

## Build and test

From the repository root with Visual Studio C++ and CMake installed, run

```powershell
cmake -S tools/tmnt2-check -B build/tmnt2-check -A Win32
cmake --build build/tmnt2-check --config Release
python tools/tmnt2-check/smoke.py build/tmnt2-check/Release/TMNT2-Check.exe
```

The Python test uses a copy of the utility as its PE sample. An optional second argument
selects a local game EXE to copy into the temporary test directory. The test runs the checker
with `--quiet`, which disables dialogs and requires a neighboring `TMNT2.exe`.
