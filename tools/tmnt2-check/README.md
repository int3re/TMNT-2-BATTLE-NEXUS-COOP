# TMNT2-Check 1.1.0

[Скачать для Windows · Download for Windows](https://github.com/int3re/TMNT-2-BATTLE-NEXUS-COOP/releases/download/check-v1.1.0/TMNT2-Check.exe)

## Как получить отчёт

1. Сохраните `TMNT2-Check.exe` в «Загрузки» и запустите двойным щелчком.
2. Выберите оригинальный `TMNT2.exe`. Если он уже лежит рядом с утилитой, она найдёт его сама.
3. Если рядом с EXE и утилитой нет `TMNT.DAT`, появится второе окно. Выберите в нём **`TMNT.DAT` из папки установленной игры**. Оригинальный EXE может лежать отдельно. Переносить или заменять файлы игры не нужно.
4. Рядом с утилитой появится `TMNT2-Check-1.1.0.txt`. Проверьте раздел `[Installed game | sizes in bytes]`. В строке `TMNT.DAT` должен быть размер файла. При повторном запуске новый отчёт получит номер. Точное имя указано в последнем окне.
5. Откройте свежий отчёт и прикрепите к сообщению на GitHub только TXT. Напишите, какие языки вы запускали. Если каких-то архивов нет в вашем издании, частичный отчёт тоже пригодится.

Утилита сравнивает файлы на диске с проверенной сборкой для мода 0.20.0. Отчёт содержит
хеши, результаты выборочной проверки участков EXE, имена и размеры игровых архивов. Пути,
сохранения и содержимое файлов исключены. Утилита не отправляет отчёт, не меняет файлы
игры и не запускает её. Совпадение образцов само по себе не подтверждает совместимость с модом.

## Getting a report

1. Save `TMNT2-Check.exe` to Downloads and double-click it.
2. Select the original `TMNT2.exe`. The checker finds it automatically if it is next to the utility.
3. If neither folder has `TMNT.DAT`, select **`TMNT.DAT` in the installed game directory** in the second dialog. The original executable can be in a separate folder. Leave the game files in place.
4. Open `TMNT2-Check-1.1.0.txt` next to the utility. Look for a size next to `TMNT.DAT` under `[Installed game | sizes in bytes]`. Repeat runs create numbered reports. The last dialog shows the filename.
5. Review and attach only the newest TXT to your GitHub reply. Mention the languages you tried. A partial report is still useful if your edition lacks some files.

The utility reads files locally without launching the game, modifying game files or uploading
anything. The report excludes paths, saves and file contents.

## Interpreting the report

- `Build` identifies the v0.20.0 reference and the EU original reported in [issue #1](https://github.com/int3re/TMNT-2-BATTLE-NEXUS-COOP/issues/1#issuecomment-8290875775) by full EXE SHA-256.
- The checker compares 32-byte samples at 174 distinct locations from [game.h](../../src/mod/game.h) with the reference. Another 25 locations have no reference bytes on disk and are counted separately as `memory-only`. `OUTSIDE` and `UNAVAILABLE` indicate missing or truncated ranges. Matching samples do not establish runtime compatibility.
- One-letter language archives up to 16 MiB get full SHA-256 hashes. Their names alone cannot determine the selected language.
- `ResourcesSHA256` hashes the ordered inputs of [fingerprint()](../../src/mod/netplay.cpp) without the EXE prefix. They include ten file sizes, 64 samples of up to 64 KiB from `TMNT.DAT` and up to 1 MiB from `TMNTE.DAT`. `WithReferenceExeSHA256` uses the fixed v0.20.0 EXE prefix for comparison with that mod's logs. The tool skips both combined hashes if inputs are missing, empty or unreadable.
- A match covers sampled resources only. Other languages and unsampled content may still differ.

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

The normal build needs no game files. To reproduce `reference.inc`, run
`python tools/tmnt2-check/make_reference.py path/to/TMNT2.exe` with the exact reference
build. The generator verifies the executable digest first and exports only names and hashes.
