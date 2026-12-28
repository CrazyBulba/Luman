# Взаимодействие модулей

## Потоки

| Поток | Объекты |
|-------|---------|
| UI | MainWindow, SpectrumView, LogWindow, DeviceState |
| Orchestrator | SpectralDevices |
| Meas | MeasEngine |
| Device × 3 | DeviceThread + прибор |

## Основные сигналы

```
GUI → SpectralDevices : setAll, setWL, acquire, init, abort
SpectralDevices → DeviceThread : enqueue(DeviceCommand)
DeviceThread → SpectralDevices : commandFinished, frameReady, settingsRead, status
SpectralDevices → GUI / DeviceState : обновления состояния, лог, статус
MeasEngine → SpectralDevices : requestSetWL, requestAcquire, requestSetAll, ...
MeasEngine → GUI / Viewer : spectrumFrameReady, progress, finished, error
```

Все межпоточные сигналы — `Qt::QueuedConnection`.

## Правила

- Никто не вызывает DLL напрямую из UI или MeasEngine.
- `DeviceState` обновляется только через сигналы.
- Отмена идёт через флаг + команду Abort в очередь.
- Один прибор — одна блокирующая операция.
