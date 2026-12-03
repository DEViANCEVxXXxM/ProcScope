# ProcScope // 0.1 / PS-001

[English README](../README.md). Команды сборки выполняются из корня репозитория. Готовый EXE распространяется отдельно через GitHub Releases.

Первый инженерный прототип нативного монитора Windows x86-64. Программа целиком написана на ассемблере (Intel syntax, LLVM integrated assembler); C используется только в автономных тестах. Нет CRT, .NET, драйверов, сетевых запросов, фоновых служб и необходимости запуска от администратора. EXE не подписан.

## Запуск

Распаковать архив и запустить `ProcScope.exe` на Windows 10/11 x64. Пробел — пауза / продолжение. Размер окна можно менять. Первые rate-метрики появляются после второй успешной выборки. N/A означает отсутствие валидных данных, а не нулевое потребление.

## Что есть

- CPU: системная занятость через GetSystemTimes, с вычитанием idle из kernel+user. Ограничение Windows: при более чем 64 логических процессорах API может охватывать только текущую группу.
- RAM: dwMemoryLoad через GlobalMemoryStatusEx.
- STORAGE: суммарные чтение и запись физических дисков (PDH, English counters); при недоступном счётчике N/A.
- NETWORK: суммарные RX/TX подключённых аппаратных Ethernet/Wi-Fi интерфейсов (GetIfTable2, 64-битные счётчики и фактический интервал). Виртуальные адаптеры/VPN не учитываются как отдельные устройства. Смена набора интерфейсов (LUID xor + count) либо сброс суммарного счётчика сбрасывает базу; это не полноценная обработка индивидуальных сбросов адаптеров.
- POWER: заряд батареи через GetSystemPowerStatus; на ПК без батареи N/A.
- GRAPHICS: честная заглушка GPU/VRAM, без искусственной телеметрии.

История 120 выборок, период ~1 секунда; шкалы процентов фиксированы, rate-шкалы общие для двух каналов и автоматически масштабируются. Пропуски не соединяются линиями. Значения rate округляются вниз до KiB/s. Пауза сохраняет историю, а при возобновлении сбрасывает rate-baselines. Графики ориентированы на номера выборок, не абсолютные timestamps.

## Структура

```
src/main.s         Win32 lifecycle, window messages, scheduling
src/telemetry.inc  providers, sampling, ring publishing
src/ui.inc         custom panels, graph renderer, GDI double buffering
src/data.inc       descriptors, storage, UI strings
imports/           five native DLL import definitions
build.ps1          rebuild on Windows with LLVM
build.sh           cross-compile on Linux with LLVM
 tests/            deterministic Linux tests using mocked Win64 APIs
```

В данном прототипе 8 metric slots × 120 int32 = 3840 bytes; -1 = missing/warming up. Panel descriptors use metric IDs and colors, not provider-specific logic. Для 0.2 нужна динамическая Device Registry и метрики на устройство, явные состояния unsupported/stale/error, timestamps, независимый sampler thread и GPU provider с WDDM/PDH + DXGI. Затем CPU per-core, RAM breakdown, storage latency/active time, network per-interface, процессы и сенсоры. Температуры и GPU power зависят от драйверов; не обещать универсальность.

## Сборка

Установить LLVM (clang + lld-link в PATH). Из PowerShell: `powershell -ExecutionPolicy Bypass -File .\build.ps1` (локальный build-script, политика процесса). На Linux: `sh build.sh`. Windows SDK и импортные библиотеки MSVC не нужны: lld-link создаёт import libs из .def. Сборка PE без CRT. Для FASM потребуется перенести синтаксис и макросы; LLVM выбран, потому что он доступен в среде сборки.

## Проверки и ограничения

- Cross-build: PASS, PE32+ GUI x86-64, только kernel32/user32/gdi32/pdh/iphlpapi.
- `python3 tests/run_linux.py`: PASS, реальные инструкции telemetry-модуля с MS ABI моками. Проверены ABI offsets (по описанию структуры), расчёт CPU/rate, недоступные данные, сброс сетевых счётчиков, восстановление и wrap кольца.
- Запуск, реальные Windows API, локализация PDH, GDI-отрисовка и ресурсопотребление на Windows: NOT RUN. Это не production-релиз.
- Сбор метрик пока в UI-потоке; PDH может задержать отрисовку. GDI backbuffer выделяется при перерисовке. DPI awareness, Unicode UI и сенсоры пока не реализованы. Точные замеры overhead не проводились.

API references: https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getsystemtimes ; https://learn.microsoft.com/en-us/windows-hardware/drivers/network/mib-if-row2 ; https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhaddenglishcountera ; https://learn.microsoft.com/en-us/windows/win32/api/pdh/nf-pdh-pdhgetformattedcountervalue .
