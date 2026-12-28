# Что реализовано

## Модель состояния и GUI
- DeviceState с каноническими именами и prev-копией
- Двусторонняя синхронизация виджетов ↔ DeviceState
- Логирование
- Загрузка hardware.ini и заполнение комбобоксов

## Приборы
- DevCtrl: полный набор операций + логирование ошибок
- CCD_HS101: setAll (Gain, Offset, Cooling, Exposure...), readback, ICMP-проверка, чтение статусов (температура и т.д.)

## Потоковая модель
- DeviceCommand + DeviceThread (очередь, приоритеты, runBlocking, таймауты)
- SpectralDevices как диспетчер
- Статусы приборов + отображение в GUI
- Низкоприоритетный опрос статусов

## MeasEngine
- Свой поток
- runWavelengthScan с протоколом id
- Отмена
- Интеграция с GUI и Viewer (живой график)

## Прочее
- Моки DLL
- paramconv + тест
- Окно лога
