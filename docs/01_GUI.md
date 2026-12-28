# GUI

## Ответственность

- Отображение и редактирование параметров приборов.
- Запуск/остановка процедур.
- Отображение статусов приборов.
- Лог.
- Связь с `SpectrumView`.

## Ключевые элементы

- `MainWindow` + `.ui`
- Виджеты по шаблону `*_CFG_*` (DM160, MS7504, CCD)
- Кнопки Init / Read / SetAll / Start Scan / Stop
- Лампочки статуса приборов
- `LogWindow`
- `SpectrumView` (в отдельном документе)

## Синхронизация с DeviceState

- Изменение виджета → парсинг имени → `DeviceState::setValue`.
- `DeviceState::deviceChanged` → обновление виджетов с `blockSignals`.
- Поддерживаются SpinBox, DoubleSpinBox, ComboBox, CheckBox, LineEdit, checkable Button.

## Конфигурация комплектации

При старте читается `hardware.ini` (`HardwareConfig`).  
Комбобоксы решёток, фильтров, зеркал заполняются только допустимыми позициями.

## Статусы приборов

Отображаются лампочками (`*_STATUS`):
- NotInit — серый
- Ready — зелёный
- Busy — жёлтый
- Hung — красный
- Lost — оранжевый

Старт процедуры возможен только при статусе Ready.
