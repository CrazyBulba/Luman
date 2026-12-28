#ifndef MEASENGINE_H
#define MEASENGINE_H

#include <QObject>
#include <QAtomicInt>
#include <QMetaType>
#include <QString>
#include <QVector>

class SpectralDevices;
class QEventLoop;

struct ScanParams
{
    QString mono = "MS7504";
    double startWL = 0.0;
    double stopWL = 0.0;
    int acquireTimeoutMs = 15000;
};
Q_DECLARE_METATYPE(ScanParams)

/**
 * Runs in its own thread.
 * Stitches camera frames across the wavelength range: frame width = pixels * dispersion,
 * the start of each frame equals the end of the previous one.
 * Every request carries an id; only the reply with the expected device and id is accepted.
 * Checks abort flag between steps and while waiting for a reply.
 */
class MeasEngine : public QObject
{
    Q_OBJECT
public:
    explicit MeasEngine(SpectralDevices* devices, QObject* parent = nullptr);
    ~MeasEngine();

    void requestAbort();
    bool isRunning() const;

public slots:
    void runWavelengthScan(const ScanParams& params);
    void runSingleFrame(int acquireTimeoutMs);

signals:
    void started();
    void spectrumFrameReady(const QVector<double>& wavelength, const QVector<double>& intensity);
    void singleFrameReady(const QVector<quint16>& frame);
    void progress(int current, int total);
    void finished();
    void aborted();
    void error(const QString& message);
    void logMessage(const QString& str);

    // Requests to SpectralDevices
    void requestSetWL(const QString& device, double wl, quint64 id);
    void requestAcquire(quint64 id, int timeoutMs);
    void requestSetAll(const QString& device, quint64 id);
    void requestReadDispersion(const QString& device, int grat, quint64 id);
    void requestAbortAll();

private slots:
    void onCommandFinished(const QString& device, quint64 id, bool success, const QString& description);
    void onFrameReady(const QVector<quint16>& buffer, quint64 id);
    void onValueReady(const QString& device, quint64 id, double value);

private:
    void beginRequest(const QString& device, quint64 id);
    bool awaitReply(int timeoutMs);
    bool checkAbort();

    SpectralDevices* m_devices = nullptr;

    QAtomicInt m_abort{0};
    QAtomicInt m_running{0};
    quint64 m_nextId = 1000000;

    QEventLoop* m_loop = nullptr;
    QString m_pendingDevice;
    quint64 m_pendingId = 0;
    bool m_replyOk = false;
    double m_replyValue = 0.0;
    QVector<quint16> m_lastFrame;
};

#endif // MEASENGINE_H
