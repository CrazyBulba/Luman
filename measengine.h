#ifndef MEASENGINE_H
#define MEASENGINE_H

#include <QObject>
#include <QAtomicInt>
#include <QString>
#include <QVector>
#include "devicestate.h"

class SpectralDevices;

/**
 * Runs in its own thread.
 * Orchestrates measurement steps by emitting requests to SpectralDevices.
 * Checks abort flag between steps and during waits.
 */
class MeasEngine : public QObject
{
    Q_OBJECT
public:
    explicit MeasEngine(SpectralDevices* devices, DeviceState* state, QObject* parent = nullptr);
    ~MeasEngine();

    void requestAbort();
    bool isRunning() const;

public slots:
    void runWavelengthScan(const QString& mono, double startWL, double stopWL, double step);

signals:
    void pointReady(double wavelength, double intensity);
    void progress(int current, int total);
    void finished();
    void aborted();
    void error(const QString& message);
    void logMessage(const QString& str);

    // Requests to SpectralDevices
    void requestSetWL(const QString& device, double wl);
    void requestAcquire();
    void requestAbortAll();

private slots:
    void onCommandFinished(const QString& device, quint64 id, bool success, const QString& description);
    void onFrameReady(const QVector<quint16>& buffer);

private:
    bool waitForReply(int timeoutMs);
    bool checkAbort();

    SpectralDevices* m_devices = nullptr;
    DeviceState* m_state = nullptr;

    QAtomicInt m_abort{0};
    bool m_running = false;

    bool m_replyReceived = false;
    bool m_replyOk = false;
    QVector<quint16> m_lastFrame;
};

#endif // MEASENGINE_H
