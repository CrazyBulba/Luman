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
Имитирует основные функции `psi_ccd2.dll`:
- `psiccd2_Init` / `Init`
- `psiccd2_OpenDevice`
- `psiccd2_GetData` — возвращает фейковый кадр 1024 пикселя
- Gain / Offset / Cooling
- StartWaitMeasure, AbortScan и т.д.

Сборка:
```
qmake MockPsiCcd.pro
make
```
Получишь `MockPsiCcd.dll`. Подставляй вместо `psi_ccd2.dll`.

## Общее
Оба мока пишут в `qDebug` всё, что вызывают, и хранят состояние.
Подходят для проверки GUI и логики без реальных приборов.
