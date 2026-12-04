# ProcScope — обратная передача v0.9.9.1 RC

Дата: 2026-12-04. Результат: **локальный v0.9.9.1 RC**, без публикации, тегов, коммитов и объявления v1.0. Исправлен подтверждённый дефект unwind; новых функций и изменений визуального оформления нет.

## 1. Baseline и сохранность работы

- Git HEAD: `4d9a20e` (v0.9.0). Рабочее дерево уже содержало незакоммиченный v0.9.9; оно не откатывалось. Поэтому обычный `git diff HEAD` включает работу владельца и **не является diff этой ревизии**.
- Все существовавшие файлы совпали побайтно с приложенным архивом. Из него восстановлены отсутствовавшие `AGENTS.md`, `START-OPENCODE.md`, `docs/HANDOFF.md` и два исторических файла `docs/audit/`.
- Фактический SHA-256 входного `ProcScope-v0.9.9-OpenCode-Handoff.zip`: `7fc827b13657a09bd839d25dbc9dc2f46b1dc0a5aea7b48d693e1201a1947427`. Указанный в старом HANDOFF `0f10...` не соответствует этому ZIP; происхождение того хеша не установлено. Хеш исходного EXE совпал.
- Baseline EXE: **75 776 байт**, SHA-256 `23bb58fff80af1db03fb728f9e48c12d49ed5645e7878c9098c8e96f4da4bf2b`. PE-проверка PASS; 29 исходных групп assembly/mock-тестов PASS через Windows-runner.
- Независимая пересборка исходного v0.9.9 локальным LLVM 23.1.7 дала **тот же baseline SHA-256**, несмотря на LLVM 17 в историческом отчёте.

## 2. Findings и решения

| Приоритет / статус | Место | Воспроизведение и решение |
|---|---|---|
| **P2 confirmed / fixed** | Исходный `src/main.s:358,371,381`; текущий `src/main.s:355–374,506–525` | `call mouse_logical` входил во внутреннюю метку unwind-области `wndproc`. Дополнительный адрес возврата менял положение стека, но Windows видела описание кадра `wndproc` с allocation 136. При unwind внутри helper это неверное описание; наблюдённого пользовательского падения не было. Helper вынесен за `.seh_endproc`, packed point передаётся в ECX; signed ECX/EDX и расчёт DPI сохранены. |
| **P2 confirmed / fixed (документация)** | `docs/HANDOFF.md:7–11`, `docs/ARCHITECTURE.md`, README | Несовпадение ZIP-хеша явно отмечено, а не молча заменено историческим значением. Исправлены актуальные описания registry reuse, worker cadence и размера supplemental-блока; исторические результаты сохранены. |
| **P0/P1: не подтверждены** | Проверенные модули ниже | Это результат ограниченной ревизии, не доказательство отсутствия ошибок на всех Windows/драйверах. Незавершённая приёмка остаётся release gate, а не автоматически объявленным дефектом. |

`tests/verify_asm.py` действительно завершился ошибкой на исходном v0.9.9: `call mouse_logical enters wndproc's unwind region`. Тот же отрицательный сценарий повторён на исходниках из ZIP в отдельной временной папке. На исправленном коде PASS. Новый runtime mock-тест вызывает **реальный helper** через тестовый адаптер результата: 343 пары signed-координат, включая −32768/32767, при 48–192 DPI.

Версия повышена по разделу 7.E HANDOFF: внесено исправление production-кода, поэтому новый EXE не выдаётся за прежний v0.9.9. Важность не завышается до P0/P1.

### Область инженерного просмотра

- `main.s`, `data.inc`, `loadcfg.s`: entry/exit, callbacks, shadow space, alignment, stack arguments, nonvolatile registers и unwind. Единственная запись в nonvolatile GPR — сохранённый RBX в CPUID helper; XMM6–15 не используются. Новый checker проверяет только границы **прямых именованных вызовов**, не заменяет полный верификатор ABI.
- `worker.inc`, `telemetry.inc`, `registry.inc`, `instrument.inc`: владение snapshots, SRW-lock, pause generation, stop/join, QPC budget/fallback, единицы/−1, wide arithmetic, PDH growth, histories, expiry/reuse и selected identity. Существующие fault/reset/capacity-тесты сохранены.
- `frames.inc`, `elevation.inc`, `lifecycle.inc`: startup/partial cleanup, consumer lifetime, source/target/reset/loss, mutex/handoff, bounded parsing, GUID collision refusal. Реальная ETW-доставка и cross-integrity поведение не проверены.
- `hardware.inc`, `topology.inc`, `sensors.inc`: COM/handle cleanup, bounds, optional NVML, read-only storage и отдельные provider identities. Никакого объединения PDH/NVML или новых источников.
- `ui.inc`, `explorer.inc`, `inspection.inc`, `sensor_ui.inc`, `unicode.inc`, `window_layout.inc`, `background.inc`, `studio.inc`: GDI ownership/caches, clipping/units, signed hit-testing, DPI, profile validation и explicit Save. Mock rasterization не объявлена визуальным тестом.
- Сверены история Git/CHANGELOG, исторический аудит, build scripts, imports, manifest/icon и CI. Рекомендации старого аудита не применялись как список открытых ошибок.

## 3. Изменённые файлы относительно входного архива

- Production: `src/main.s` — только исправление helper/call sites; `src/data.inc` — title/footer/tagline версии. `resources/ProcScope.manifest` и `.res` — identity `0.9.9.1`, прежние иконные payloads.
- Тесты: новые `tests/verify_asm.py`, `tests/run_windows.ps1`; дополнены `run_linux.py`, `telemetry_test.c`, `etw_abi.c`, `etw_abi.h`, `verify_pe.py`; один дополнительный шаг в `.github/workflows/build.yml`.
- `resources/make_icon.py --resources-only` позволяет обновить manifest resource из **существующего** ICO, не перегенерируя утверждённую иконку.
- Документы/хеши: `AGENTS.md`, `CHANGELOG.md`, `README.md`, `SHA256.txt`, `docs/ARCHITECTURE.md`, `HANDOFF.md`, `README.ru.md`, `VALIDATION.txt`, `WINDOWS-TEST.md`, этот отчёт и два новых обезличенных журнала `docs/audit/RC-*.txt`.
- `build.ps1`, `build.sh`, imports и остальной production-код в этой ревизии не изменены. Никаких новых production-зависимостей; C, Python, CRT и libiconv используются **только тестами**.

## 4. Автоматические проверки

Среда: Windows x64; clang/LLD **23.1.7**, MSVC **19.44.35230** (каталог toolset `14.44.35207`), Windows SDK **10.0.26100.0**, Python **3.14.4**, существующий Git for Windows/libiconv. Новые инструменты не устанавливались.

| Проверка / команда | Результат |
|---|---|
| `python tests/verify_asm.py` | PASS; исходный ZIP — ожидаемый FAIL на nested helper |
| `.\tests\run_windows.ps1` | PASS: **30 групп** реальных assembly routines с мóками; отдельно checker и SDK assertions |
| `clang -std=c11 -fsyntax-only tests/etw_abi.c` | PASS, настоящий SDK без mocks; включая ETW, load config, MIB, PDH, memory, DXGI, storage и UI layouts |
| `cl /nologo /std:c11 /Zs tests/etw_abi.c` | PASS, тот же настоящий SDK |
| Две сборки в новых `build/audit-final-first`, `build/audit-final-second` | PASS: заново собраны все OBJ/import libs, одинаковый SHA-256 |
| `python tests/verify_pe.py ProcScope.exe` | PASS: AMD64 GUI, allowlist, no CRT/CLR, W^X, ASLR/NX, asInvoker/PerMonitorV2, load flag `0x800`, manifest identity и **каждый** ICO image payload |
| `python -m py_compile ...`, `git diff --check` | PASS; Git предупреждал о LF/CRLF, whitespace errors нет |
| `python3 tests/run_linux.py` именно в Linux | **NOT RUN**: в WSL только docker-desktop без clang/Python; Docker daemon недоступен. Native mock PASS не переименован в Linux PASS |
| GitHub CI | **NOT RUN**; ничего не отправлялось в GitHub |

Полный журнал: [`audit/RC-AUTOMATED-TESTS.txt`](audit/RC-AUTOMATED-TESTS.txt).

### Сборка и воспроизводимость

Для двух чистых сборок выполнены те же команды, что в `build.ps1`: `clang --target=x86_64-pc-windows-msvc -c src/main.s -I src`, отдельный `loadcfg.s`, `lld-link /lib` для отсортированных `imports/*.def`, затем `/entry:start /subsystem:windows /machine:x64 /nodefaultlib /dynamicbase /nxcompat /highentropyva /brepro /manifest:no` с `.res`. Менялись только выходные каталоги.

Прямой запуск исходного `build.ps1` был заблокирован локальной политикой подписи файла. Политика и Zone.Identifier **не менялись**; команды компилятора выполнены напрямую. `build.sh` также успешно выполнен существующим Git Bash/Windows LLVM и воспроизвёл финальный SHA-256 двух чистых сборок, включая все version labels.

ICO SHA-256 остался `8f47605cacccc4078fae47153eefdf155df5a15e7c874687417c20cd392f84e2`.

## 5. Реальная Windows — отдельно от mocks

Точный проверенный EXE: SHA-256 `7f939b296feea3cf72cd0f620db1df248afc2fdcb6e2dcaf41e294e974cef5e5`.

Windows 11 Pro N **10.0.28000 x64**, обычный token, DPI 96. В одноразовую scratch-папку скопирован доверенный собранный EXE и помещён **неисполняемый текстовый** `pdh.dll`. Не повышались права, не сохранялся профиль, не включались ETW/температура дисков, не менялись системные настройки.

- **PASS:** запуск, создание HWND; key/click/drag/release dispatch не зависли. Это не утверждение о внешнем виде или точности положения ползунка.
- **PASS:** второй экземпляр восстановил первый и завершился с code 0.
- **PASS:** после 12 секунд наблюдения процесс отвечает; проверенные PDH/DXGI/DWM/IPHelper/PowrProf/NVML modules находятся под System32; локальный invalid PDH не подхвачен.
- **PASS:** существующая команда tray Exit выполнена через `WM_HOTKEY/6`, штатный stop/join и exit code 0.
- Единственная конечная точка: **17 GDI objects, 282 handles**. Это **не** измерение утечки и не оценка многозадачной производительности.

Журнал: [`audit/RC-WINDOWS-SMOKE.txt`](audit/RC-WINDOWS-SMOKE.txt). Проверка loader относится только к этому OS/build и сценарию с invalid PDH; это не полная матрица DLL/search/UAC для Windows 10/11. Предыдущий baseline также прошёл короткий loader/start/exit smoke.

## 6. Оставшиеся gates / ограничения

**NOT RUN на новом RC:** UAC accept/cancel/alternate credentials и elevated handoff; игра/DXGI/KERNEL, потеря событий и crash recovery; hot-plug/capacity под реальной нагрузкой; cadence under load; mixed-DPI визуальная проверка; численная сверка CPU/RAM/PDH/NVML/network; многочасовой CPU/RAM/GDI/handle soak; Windows 10 1703+; другие GPU/API/anti-cheat. Отдельный внешний независимый аудит также не подменяется этой ревизией.

Отложенные функции по-прежнему не реализованы: VPN/WWAN, NVML↔DXGI matching, новые PDH diagnostics, настоящий one-line HUD, signing. EXE остаётся unsigned; SHA-256 не является Authenticode или подтверждением происхождения ZIP.

**Одно следующее действие:** при возможности владельца выполнить сценарий DXGI/AUTO и forced KERNEL из `WINDOWS-TEST.md` на этом точном EXE с фиксацией игры/API/режима и provider diagnostics. До завершения остальных gates — только RC, не v1.0.

## 7. Пакет обратной передачи

- Актуальный EXE: **75 776 байт**, SHA-256 **`7f939b296feea3cf72cd0f620db1df248afc2fdcb6e2dcaf41e294e974cef5e5`**.
- Пакет: `X:\src\ProcScope\dist\ProcScope-v0.9.9.1-RC-Handoff.zip`.
- Содержит source + один актуальный EXE + tests + resources + docs + `SHA256.txt`, `FILE-SHA256.txt` и `RC-AUDIT.patch` **относительно входного ZIP**, не старого Git HEAD. Для EXE/RES бинарные изменения перечислены в patch с SHA-256; сами файлы входят в пакет.
- Отдельный diff: `X:\src\ProcScope\dist\ProcScope-v0.9.9.1-RC.patch`. Хеш ZIP — в соседнем `.zip.sha256`; он не включается в собственное содержимое ZIP.
- Build cache, `.git`, старые EXE и приватные диагностические сведения не включаются. Незакоммиченная работа владельца сохранена; commit/push/publish/tag не выполнялись.
