#ifndef MEASENGINE_H
#define MEASENGINE_H

#include <QObject>
#include <QThread>
#include <QAtomicInt>
#include <QString>
#include <QVariantMap>
#include "spectraldevices.h"
#include "devicestate.h"

/**
 * MeasEngine — единый движок для выполнения процедур измерения.
 *
 * Работает в отдельном потоке. Выполняет план шагов:
 * setWL → wait → acquireFrame → process → emitPoint.
 *
 * Поддерживает отмену между шагами (атомарный флаг).
 * Параметры берутся из DeviceState.
 *
 * Ближайшая реализация: runWavelengthScan().
 * Позже — обобщённый список шагов.
 */
class MeasEngine : public QObject
{
    Q_OBJECT

public:
    explicit MeasEngine(SpectralDevices* devices, DeviceState* state, QObject* parent = nullptr);
    ~MeasEngine();

    // Запуск скана по длине волны (блокирующий в текущем потоке, вызывать из рабочего потока)
    void runWavelengthScan(const QString& mono, double startWL, double stopWL, double step);

    // Управление
    void requestAbort();
    bool isRunning() const;

signals:
    void pointReady(double wavelength, double intensity);   // точка спектра
    void progress(int current, int total);                  // прогресс
    void finished();
    void aborted();
    void error(const QString& message);
    void logMessage(const QString& str);

private:
    // Вспомогательные шаги
    bool stepSetWL(const QString& mono, double wl);
    bool stepWaitDevice(const QString& mono, int timeoutMs = 30000);
    bool stepAcquireFrame();
    double stepProcessFrame();   // пока — сумма пикселей

    SpectralDevices* m_devices = nullptr;
    DeviceState* m_state = nullptr;

    QAtomicInt m_abortRequested{0};
    bool m_running = false;
};

#endif // MEASENGINE_H
