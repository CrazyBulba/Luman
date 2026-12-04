# Mock-библиотеки для тестирования без железа

## MockDevCtrlDll

Имитирует основные функции `Devctrl.dll` (InitDeviceEx2, SetWaveLength, SetTurret, затворы, фильтры, щели и т.д.).

### Как использовать

1. В `Luman.pro` раскомментируй строку:
   ```
   CONFIG += mock_devices
   ```
2. Пересобери проект.
3. В коде загрузки DLL временно подменяй путь на мок (или собирай мок как отдельную DLL и клади рядом).

### Сборка отдельной DLL (рекомендуется)

Можно создать маленький `.pro` только для мока:

```
TEMPLATE = lib
CONFIG += dll
TARGET = MockDevctrl
SOURCES += MockDevCtrlDll.cpp
HEADERS += MockDevCtrlDll.h
```

Получишь `MockDevctrl.dll`. Затем в `DevCtrl::loadDevice` подставляй её вместо настоящей.

### Что умеет
- Хранит состояние (длина волны, решётка, фильтр, затвор, щель, зеркало).
- Пишет в qDebug всё, что вызывают.
- `IsOperationFinished` / `GetDeviceError` работают.
- Возвращает тип устройства 18 (DM160).

Подходит для проверки GUI и логики `setAll` без подключения приборов.
