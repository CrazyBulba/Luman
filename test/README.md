# Mock-библиотеки для тестирования без железа

## MockDevCtrlDll
Имитирует основные функции `Devctrl.dll`.

Сборка:
```
cd test
qmake MockDevctrl.pro
make
```
Получишь `MockDevctrl.dll`. Подставляй её вместо настоящей `Devctrl_*.dll`.

## MockPsiCcd
Имитирует `psi_ccd2.dll`. Есть все **required** символы текущего `CCD_HS101::loadDll`:
- `psiccd2_Init`, `GetDevCount`, `OpenDevice`, `CloseDevice`
- `GetCameraState`, `GetParameters`, `GetGain`, `GetOffset`, `GetRegions`
- `SetAcqMode`, `StartWaitMeasure`, `GetData` (фейковый кадр 1024 px)
- Gain / Offset / Cooling, AbortScan

Сборка:
```
qmake MockPsiCcd.pro
make
```
Получишь `MockPsiCcd.dll`. Подставляй вместо `psi_ccd2.dll`.

## Общее
Оба мока пишут в `qDebug` всё, что вызывают, и хранят состояние.
Подходят для проверки GUI и логики без реальных приборов.

## MockDevCtrl (обновлено)

Мок повторяет контракт, который использует текущая программа:

- `GetTurretPos` / `SetTurret` — индекс решётки **1-based** (1..4)
- `GetTurretPosName(panel, pos, name)` — имя вида `1200;500`
- `GetWaveLength(index)` — длина волны решётки по индексу 1..4 (также понимает маску панели 1/2/4/8)
- `SetWaveLength` — сохраняет WL для соответствующей решётки
- `SetSlitWidth(panel, width, IsSpectralWidth)` — третий аргумент есть; `false` = μm
- `GetSlitWidth` — раздельно для SLIT1 (2000 μm) и SLIT2 (500 μm)
- `GetFilter` / `GetMirrorPos` — 1-based
- `SetFilterControl` / `GetFilterControlState`
- `GetCurGratingParam`
