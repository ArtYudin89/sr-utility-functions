# `sr-utility-functions` — Универсальная `UtilityFunctions.dll` для Space Rangers HD

Единая обратная совместимая сборка `UtilityFunctions.dll` (мод `Tweaks/UtilityFunctionsPack`) для всех основных веток Space Rangers HD: A War Apart — **Original** (`2.1.2442` / `2.1.2448`), **Universe** (`2.1.2468` / `2.1.2500`) и **Redux** (`2.1.2500`).

> **English summary:** Drop-in universal 32-bit x86 `UtilityFunctions.dll` for Space Rangers HD (`Mods\Tweaks\UtilityFunctionsPack\DATA\UtilityFunctions.dll`). Combines the full superset of all 52 exported functions used across Original, Universe, and Redux mods, and eliminates hardcoded `Rangers.exe` virtual addresses (`0x401A10`, `0x402F20`, `0x403FA8`) in favor of Delphi VMT resolution and signature verification.

---

## Зачем это нужно

В экосистеме модов Space Rangers HD накопилось три несовместимых бинарника `UtilityFunctions.dll`:
- **Original** (`~392 КБ`, 2022) — старый набор функций;
- **Universe** (`~650 КБ`, 43 экспорта) — нет 9 функций, которые появились в Redux;
- **Redux** (`~646 КБ`, 52 экспорта) — полный набор экспортов, но с зашитыми абсолютными адресами `Rangers.exe`.

При смешивании модов из разных лагерей (например, Redux + Universe / Solar / FHD) возникают две проблемы:
1. Если в папке `Mods\Tweaks\UtilityFunctionsPack\DATA\` оказалась более старая DLL (43 экспорта), моды, вызывающие новые функции (`GetPlayerQuestTarget`, `PlanetTextQuestId`, `GetShipSystemKills`, `GetStarEventTurn`, `GetPlayerPlanetBattleStat` и их сеттеры), падают при обращении через `ImportedFunction('UtilityFunctions', ...)`.
2. Старая реализация жёстко зашивала 3 адреса Delphi RTL из `Rangers.exe`: `GetMem = 0x401A10`, `FreeMem = 0x402F20`, `TObject.Create = 0x403FA8`. На ранних сборках `Rangers.exe` (`2.1.2442`, `2.1.2448`) по этим адресам лежит другой код, а в части сборок 2026 года `TObject.Create` сместился с `0x403FA8` на `0x40457C`.

---

## Что изменено в универсальной сборке

1. **Полное надмножество всех 52 экспортов** (`src/UtilityFunctions.def`):
   - Проверено по всем `.rson`-скриптам лагерей Original, Universe и Redux — все вызываемые через `ImportedFunction('UtilityFunctions', ...)` функции входят в этот набор из 52 экспортов.
   - Сохранены точные C-имена без декорирования и соглашение вызова `__cdecl` (полная бинарная совместимость, простая замена файла).
2. **Ноль зашитых адресов `Rangers.exe`:**
   - Удалены жёсткие адреса `0x401A10` (`GetMem`), `0x402F20` (`FreeMem`) и `0x403FA8` (`TObject_Create`).
   - В `ShipJoinToScript` выделение и инициализация `TScriptShip` переведены на стандартный слот Delphi VMT `vmtNewInstance` (`*((void**)vmt_TScriptShip - 3)`), который вызывает собственные `InstanceSize → GetMem → InitInstance` самого `Rangers.exe` через чистый `__declspec(naked) __cdecl` переходник в Delphi `register` ABI. Проверено на 7 сборках `Rangers.exe` от `2.1.2442` (11.04.2022) до `2.1.2500` (28.11.2026).
   - `TList.Add` и `TList.Delete` резолвятся относительно `vmt_TList[-1]` (`TList.Destroy`) с проверкой 12-байтового пролога и запасным сканированием в окне `+0x300` (подтверждено совпадение прологов на всех 7 сборках `2.1.2442`–`2.1.2500`).
   - Переходник вызова методов `TList` оформлен как `__declspec(naked) __cdecl`, что исключает риск порчи регистров и конфликта с оптимизацией FPO (`/O2`).
3. **Устойчивость и воспроизводимость сборки:**
   - Защита `SFT()` от `fopen == nullptr` (если каталог `Documents\SpaceRangersHD` ещё не создан).
   - Исходники переведены из UTF-16BE в UTF-8 для нормальных git-диффов.
   - Статическая линковка CRT (`/MT`) — DLL не требует установки сторонних пакетов `VCRUNTIME140.dll`.
   - Автоматические проверки после каждой сборки: загрузка 32-битной DLL (`tests/test_dll.cpp`), проверка всех 52 экспортов, дымовые тесты чистых математических/строковых функций и статическая PE-проверка (`tests/verify_pe.py` — x86, 52 экспорта, статический CRT, 0 старых хардкод-VA в `.text`).

---

## Установка

1. Скачайте `UtilityFunctions.dll` из Releases / артефактов GitHub Actions (или соберите локально).
2. Замените файл:
   ```text
   <Папка игры>\Mods\Tweaks\UtilityFunctionsPack\DATA\UtilityFunctions.dll
   ```
   *(Перед заменой сохраните резервную копию исходного файла.)*

---

## Сборка из исходников (Windows, MSVC x86)

Требования: Visual Studio 2022 (компонент `Desktop development with C++`, набор инструментов x86) и Python 3.9+.

```powershell
.\build.ps1
```

Скрипт:
1. Соберёт `build\x86-release\UtilityFunctions.dll` (x86, Release, `/MT`, `/O2`, `.def`).
2. Соберёт и запустит `build\x86-release\test_dll.exe` (проверка загрузки и экспортов).
3. Запустит `tests\verify_pe.py` (проверка PE-заголовков, 52 экспортов, статического CRT и отсутствия зашитых VA).

Также поддерживается сборка через CMake:
```powershell
cmake -B build -A Win32
cmake --build build --config Release
```

---

## Авторство и границы лицензии

- Исходный мод `UtilityFunctionsPack` и базовая реализация функций `CustomFunctions` созданы **Klaxons, denball** и участниками сообществ Space Rangers HD Universe / Redux (`ModuleInfo.txt`: `Author=Klaxons, denball`).
- Все доработки этого репозитория — динамический резолвер VMT/сигнатур, ABI-переходники, сборочные скрипты (`CMakeLists.txt`, `build.ps1`, CI) и автотесты (`tests/`) — распространяются под лицензией **GNU GPL v3 или новее** (см. [`LICENSE`](./LICENSE), Copyright ArtYudin89).
- Ресурсы игры Space Rangers HD и исходный код сторонних модов вне указанных доработок принадлежат их правообладателям; код из чужих декомпиляций движка в репозитории не используется.
