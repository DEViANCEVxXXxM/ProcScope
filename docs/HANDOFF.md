# ProcScope — временная передача разработки Sol 6.1 / OpenCode

**Актуализация:** v0.10.0 HUD preview — новая экспериментальная ветка после v0.9.9.1 RC. См. начало README.md и текущий VALIDATION.txt; весь аудит ниже относится к исторической контрольной точке.

Дата передачи: 4 декабря 2026. База: v0.9.9 Release Candidate. Разработчик продолжает локальный проект под контролем владельца; прежний чат не нужен для начала работы. Это актуальный инженерный контекст, не новая спецификация и не разрешение на расширение продукта.

**Обратная передача после ревизии:** текущий локальный кандидат — **v0.9.9.1 RC**. Исправлена граница Win64 unwind у `mouse_logical`, расширены регрессионные и SDK-проверки. Актуальные результаты, хеш, ограничения и состав пакета: [`RC-AUDIT.md`](RC-AUDIT.md). Исторические сведения ниже сохранены; пользовательские PASS v0.9.9 не считаются приёмкой нового EXE.

Фактический SHA-256 приложенного `ProcScope-v0.9.9-OpenCode-Handoff.zip`: `7fc827b13657a09bd839d25dbc9dc2f46b1dc0a5aea7b48d693e1201a1947427`. Указанный ниже `0f10...` не совпадает с этим ZIP; его происхождение не подтверждено. Исходный EXE и все ранее существовавшие файлы рабочего дерева совпали с приложением побайтно.

## 1. Начальная точка и источники истины

- В архиве исходный пакет v0.9.9, EXE 75 776 байт (74 КиБ), тесты, ресурсы, документы и CI. Исходный EXE SHA-256: `23bb58fff80af1db03fb728f9e48c12d49ed5645e7878c9098c8e96f4da4bf2b`. Исходный ZIP SHA-256: `0f10f23d6b2c589fdc42f28a717108eeb63ddd10e96b07d52f5607049c2a5ebd`.
- Передача не меняет производственный код, EXE, тесты или старые документы. Добавлены только AGENTS.md, этот файл, стартовый промпт и исторический аудит. Тесты Linux и PE повторно выполнены при упаковке: 29/29 групп + PE PASS, clang/LLD 17.0.0; реальный запуск Windows в среде упаковки не выполнялся.
- Прочитать `AGENTS.md`, этот файл, верхний раздел `README.md`, `docs/ARCHITECTURE.md` (особенно последние дополнения), `docs/VALIDATION.txt`, `docs/WINDOWS-TEST.md`, `CHANGELOG.md`, `SECURITY.md`, `CONTRIBUTING.md`. Затем искать нужные функции в src, читать тесты рядом с изменениями. Не надо держать весь код в контексте одновременно.
- Документы накапливались исторически: раннее описание append-only реестра, полного секундного ожидания и ANSI/UI в ARCHITECTURE/README устарело; актуальные дополнения v0.9.8–v0.9.9 и код имеют приоритет. В WINDOWS-TEST.md и VALIDATION.txt статус NOT RUN относится к среде сборки до последующих пользовательских тестов; результаты владельца ниже дополняют его, но не подтверждают все подпункты. Найденные противоречия в текущем описании можно аккуратно исправить, не стирая исторические результаты.
- `docs/audit/v0.9.6-review.md` — полный исторический внешний аудит, не руководство к автоматическому применению патчей. Его исходные заготовки и рекомендации частично заменены более корректными решениями. Дополнение от повторной ревизии v0.9.7 пересказано ниже.

## 2. Идея, продукт и приоритеты

ProcScope — компактный нативный аппаратный монитор и игровой HUD для Windows. Идея: показать реальные ресурсы компьютера без зависимости от большого runtime. Не конкурент всей функциональности HWiNFO/RTSS; первая версия должна быть узкой, понятной и надёжной. Одна переносимая программа, без установки, без обязательной сети и без внедрения в игры. Никакой продажи, публикации или смены лицензии без решения владельца (текущая лицензия MIT).

Стиль: лаконичный cyberbrutalism, тёмный фон, строгая геометрия, CPU кислотно-зелёный, RAM циан, GPU маджента, disk оранжевый, network синий. Цвет для семантики, не декора. Сохранить исходную иконку v0.7 (владелец отверг альтернативные). Одна постоянная навигация, информативные графики, контекстные подсказки; не дублировать показатели без необходимости. На данном этапе feature freeze. Не добавлять в футер рекламные заявления вроде LOCAL ONLY. Английский UI; русскоязычная коммуникация и quick start.

Цель производительности — низкие накладные расходы в фоне и отзывчивость мыши на 240 Гц без непрерывной перерисовки. Это не обещание 240 FPS и не повод для busy loops. Отделять размер файла от working set/private commit, измерять фактическую производительность.

## 3. Среда владельца

Из прошлых рабочих сессий (проверить локально, не считать жёсткими требованиями): Windows 11 x64, репозиторий `X:\src\ProcScope`, LLVM `C:\Program Files\LLVM\bin`, монитор 240 Гц, Ryzen 9 3950X (SMT отключён намеренно, 16C/16T), RTX 3090, 32 GB RAM, несколько SSD/HDD, Realtek GbE с согласованной скоростью 100 Mb/s. Не менять SMT/сетевые настройки, драйверы, UAC или конфигурацию владельца ради проверки. Не предполагать, что OpenCode имеет WSL, SDK, admin или доступ к GitHub; проверять доступность, отмечать блокеры. Не создавать параллельный стек инструментов без необходимости.

## 4. Карта кода и инварианты

| Файлы | Назначение / что проверять |
|---|---|
| `src/main.s`, `data.inc`, `loadcfg.s` | entry, Win64 macros, wndproc, сообщения, данные, вычисляемый из labels размер snapshot, PE Load Config. ABI, стек, unwind, sections. |
| `worker.inc`, `telemetry.inc` | сбор и публикация под SRW lock, pause generation, CPU/RAM/PDH/network/power, QPC cadence. UI не ждёт lock; нельзя вызывать медленные API под ним. |
| `registry.inc`, `hardware.inc`, `topology.inc`, `instrument.inc` | типизированные стабильные идентификаторы устройств, DXGI/CPUID, топология, дополнительные счётчики, self overhead, per-device метрики и истории. |
| `sensors.inc`, `sensor_ui.inc` | опциональный NVML #0 и температура дисков, отдельные источники и единицы, отказ API/N/A. |
| `ui.inc`, `explorer.inc`, `inspection.inc`, `unicode.inc`, `window_layout.inc` | GDI, layout/hit-test, кэш графиков, hover, Unicode, DPI, рабочая область. |
| `background.inc`, `studio.inc` | tray, hotkeys, external HUD, 5 пресетов, 14 аппаратных метрик, 40-byte HKCU profile, независимый масштаб/позиция/прозрачность, двойная буферизация. |
| `frames.inc`, `elevation.inc`, `lifecycle.inc` | ETW DXGI/DxgKrnl, отбор событий и кольцо, on-demand runas, проверка профиля, мьютекс, очистка и handoff. |
| `imports/*.def`, `resources/`, build scripts | allowlist системных DLL, оригинальная иконка, встроенный manifest, `/brepro`, никакого CRT. |
| `tests/run_linux.py`, `telemetry_test.c`, `verify_pe.py`, `etw_abi.*`, `.github/workflows/build.yml` | реальные asm routines с Win64 mocks, PE структурные проверки, независимые Windows SDK layout assertions и CI. Не считать mock реальной Windows. |

- 128 записей по 1216 байт; ключи CPU group/index, network LUID, GPU LUID/node, disk PDH instance. 120 отсчётов истории, два канала; -1 означает N/A. В v0.9.9 при заполнении переиспользуется только не-CPU запись, отсутствующая ≥120 опубликованных отсчётов и не замеченная в текущем цикле; reset history/baselines/cache, UI selection проверяет identity. Не возвращать append-only и не переразмечать активные устройства.
- Worker приблизительно 1 s start-to-start через QPC и interruptible wait, при ошибке/overrun полное ожидание, без догоняющих bursts. UI timer 250 ms плюс event-driven hover, snapshot copy nonblocking. Pause/resume с gap. Не путать 120 samples с гарантированными 120 s.
- CPU load from time deltas; частоты OS reported, не effective clocks. RAM commit, available, cache, pool, peak не складывать без учёта пересечений. Self CPU нормирован на все активные логические процессоры; WS/Private разные величины.
- GPU PDH — busiest observed engine, не сумма процентов; known software adapters исключаются. Dedicated/shared PDH отдельно; NVML utilization и FB used независимы, #0 не сопоставлен DXGI. Данные Steam ≠ автоматически ошибка ProcScope; сравнивать семантику и окно.
- Physical Ethernet/Wi-Fi only (scope указан), QPC общий для таблицы; baseline reset on clock failure. PDH buffer 1 MiB, одна bounded retry до 8 MiB, лимиты 32768 items / 4096 engines. Не расширять сеть без решения проблемы double counting.
- ETW off по умолчанию. AUTO DXGI PresentStart one swapchain, fallback DxgKrnl Present_Info one thread, G forced KERNEL. Кольцо 512 интервалов, plot последние 120, 1% low = 1/mean slowest ceil(N/100), N≥100; not displayed FPS. Source/target switch reset, loss invalidates, F/F restart. Counters RAW/TYPE/PID/INTERVALS — diagnostic cumulative, не FPS. Сессия `ProcScope-Frames-Session-<session ID>`, deterministic GUID, одна попытка recovery только matching GUID. Legacy PID sessions не чистить автоматически. Не менять фильтры ETW без воспроизведения.
- Один экземпляр на Windows session: Local mutex; elevated validated restart до 15 s. Normal duplicate restore best effort, UIPI не ослаблять. UAC only explicit: failure 5 -> предложение restart, cancellation leaves original; transfer profile and HUD/source transiently, no implicit registry saves. Other-admin account / HKCU не проверены. Manifest asInvoker + PerMonitorV2, Load Config 0x800, NVML System32; реальное loader behavior pending. Unsigned, SHA не заменяет Authenticode.
- Unicode: bounded UTF-8 metadata (95 bytes) из UTF-16 network/DXGI, wide GDI conversion, clipping by measured width, preserve surrogate boundaries; storage descriptors ASCII. Не вводить activeCodePage UTF-8 как замену wide GDI. DPI: 1180x940 nominal outer, min 900x700 scaled, cap work area, existing fit-down; HUD scale independent. Сохранять оригинальный иконный ресурс при сборке.

## 5. История и важные уроки

- v0.1–0.4: native monitor → worker, histories, device registry, постоянная sidebar, topology, real hardware data; никакой fake GPU.
- v0.5–0.5.1: IOPS/latency/active time, link, self overhead и graph inspector; мышь при 250 ms UI timer была медленной, WM_MOUSEMOVE + cached GDI frame решили. Не связывать hover с частотой опроса.
- v0.6–0.7: optional NVML/disk sensors, tray, external HUD/Studio; disk temp off (может будить диск); profile explicit Save, HUD off at launch, close-to-tray opt-in.
- v0.8–0.9.1: ETW capture and fallback. Важный найденный дефект ABI `EVENT_TRACE_LOGFILEA` x64: 448 bytes, BufferCallback offset 400, EventRecordCallback offset 424. Исправлено и проверено независимым layout model, SDK CI предусмотрен. Не доверять ручным смещениям без проверки.
- v0.9.2–0.9.4: оба источника показали 60 events/s и 16.7 ms в Dark Souls Remastered, Steam 60 FPS (на той версии, не доказательство displayed FPS). Пользователь видел разницу GPU Load (примерно 26–27 vs 57–60), причина ещё не доказана. Добавлены compact STRIP, explicit UAC restart, reusable HUD offscreen buffer + single BitBlt против flicker.
- v0.9.5: баг sensor inspector — наследовались KiB/s от графика диска/сети; исправлено явным указанием units для каждого графика, включая MIN/AVG/PEAK. Не повторять.
- v0.9.6: раздельные PDH/NVML и VRAM metrics, Commit Peak, self data invalidation. Аудит выявил DLL planting, stale ETW, duplicates, Unicode/DPI, PDH capacity, registry etc.
- v0.9.7: asInvoker/PerMonitorV2, Load Config 0x800, /brepro, named mutex + handoff, deterministic ETW GUID/name, footer statuses, modifiers, corrected Studio hint. Внешний повторный аудит пересобрал EXE (точный hash `c420f559358dee137dca001e8a4e5aa7db1d4c29b2b385f8cb1aed39162c9d99`), подтвердил PE, offsets, tests, но не проверял Windows loader. Указал QUERY WNODE flag, restore duplicate, оставшиеся UI и reliability. Это не новый открытый список: следующий релиз исправил часть.
- v0.9.8: wide rendering, DPI/work area, sidebar wheel only, best-effort restore, QPC network, bounded PDH retry, WNODE query flag, ETW error labels, Studio labels, legacy cleanup docs.
- v0.9.9: QPC wait budget и reclamation при capacity. Feature freeze. Открыто: VPN/WWAN, more PDH diagnostics, true one-line HUD (STRIP пока не настоящий one-line), signing, NVML/DXGI matching; отложены, не обязательные новые функции для RC.

## 6. Приёмка: последние результаты владельца

Для **v0.9.9** владелец сообщил 4 декабря (без приложенных логов/метрик, duration/OS-build/config details не предоставлены):

| Gate | Статус |
|---|---|
| Обычный запуск, UAC, один экземпляр | PASS (user-reported) |
| Ограничение поиска DLL | PENDING |
| DXGI/KERNEL в реальной игре на текущем RC | PENDING |
| Отсутствие мерцания HUD | PASS (user-reported) |
| Unicode и DPI | PASS (user-reported) |
| Сверка аппаратной телеметрии | PENDING |
| Длительный CPU/RAM/GDI тест | PASS (user-reported, численных результатов нет) |
| Повторный независимый аудит RC | PENDING |

Эти PASS не доказывают все комбинации DPI, UAC alternate credentials, ETW crash recovery, конкретные игровые API или отсутствие утечек на любых конфигурациях. Live loader, ETW cleanup/hotplug/cadence и SDK CI остаются отдельно неподтверждёнными, если не получена новая evidence. Владелец сейчас не может выполнить остальные тесты. Не повторять запрос сразу и не выставлять PASS из mock. Ранние игровые результаты и v0.9.7 аудит — полезная история, не текущая регрессия. При необходимости безопасный тест loader: только non-executable invalid dummy DLL в scratch папке, обычный запуск, проверка путей модулей; не запускать недоверенный код и не повышать права scratch copy.

## 7. Задание на время передачи: RC audit / targeted fixes

Выполнять последовательно в рамках одной задачи; не останавливаться после плана, если есть безопасные доступные проверки. Не делать релиз v1.0 без согласия владельца.

A. Вход: проверить git status и локальную версию, hash, окружение, тестовые команды. Не перезаписывать чужие незакоммиченные правки. Снять baseline PASS/FAIL/NOT RUN и сохранить diff небольшим.

B. Полная инженерная ревизия: entry/exit, Win64 ABI (shadow space, 16-byte alignment before call, nonvolatile registers including XMM6-15, stack arguments and unwind), structures against SDK, API failures and resource cleanup, shared-state ownership, stop/join, ETW callback lifetime, mutex/handoff, locks, bounds, signed/unsigned math, rounding/sentinel, history/wrap and identity, QPC fallbacks, GDI object lifetimes, DPI/hit-test, Unicode buffers. Проверить не только happy path: malformed/truncated/oversized data, partial init, OOM, counters reset, loss, disconnect, shutdown. Привязать каждый дефект к коду и тесту, не гадать. Не исправлять только строку вывода, если сломана семантика.

C. Исправить подтверждённые P0/P1 дефекты минимальными логическими патчами, добавить regression test, затем полная сборка и тесты. При серьёзной проблеме архитектуры показать причину и варианты; не устраивать широкий рефакторинг. Не ослаблять защиту. Не внедрять deferred features. Низкоприоритетный риск документировать. Не обязательно менять код, если существенных дефектов нет.

D. Gate: чистая Windows cross-build/нативная сборка по доступности, PE verification, полный Linux suite (WSL если уже есть), SDK ABI test если SDK есть, две чистые сборки с тем же LLVM и сравнение hash, проверка icon, manifest, import list, no CRT/driver. Сборки разными версиями LLVM могут отличаться; сравнение baseline hash осмысленно с одинаковым toolchain/config. Если Windows smoke tests безопасны и разрешены, записать точный EXE hash и фактические результаты; не менять настройки, не эскалировать, не останавливать чужие ETW. Невыполнимое — NOT RUN с причиной.

E. Если внесены исправления production — подготовить v0.9.9.1 (RC follow-up; сначала синхронизировать все version labels/docs и checksum, не выпускать публично). Если исправлений нет, оставить v0.9.9. Документацию-only явно отделить от production changes. Обновить `docs/HANDOFF.md` или добавить краткий отчёт в `docs/RC-AUDIT.md`. Итог: один актуальный пакет source + EXE + tests + docs + SHA256; не включать build cache, старые EXE или приватные логи. Если не можешь собрать — не выдавать старый EXE за новый.

## 8. Формат обратной передачи в ChatGPT / владельцу

Кратко по-русски: baseline версия/hash; изменённые файлы и причины; findings P0/P1/P2 (confirmed/fixed/open, file:line, reproducer); тесты с командами, toolchain, PASS/FAIL/NOT RUN, логами; реальная Windows отдельно; новый EXE SHA-256/размер если собран; ограничения/решения, принятые без владельца; remaining gates и одно следующее действие. Приложить diff (или git commit id, если владелец разрешил commit), актуальный пакет или его точный локальный путь. Не делать push, publish, tag release без согласия.

Принцип: суть работы не в количестве изменений, а в достоверности результата. Если после ревизии v0.9.9 остаётся лучшим RC — это нормальный исход.
