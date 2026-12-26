#ifndef SPECTRALDEVICES_H
#define SPECTRALDEVICES_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVector>
#include "devicestate.h"
#include "devicethread.h"

/**
 * Thin dispatcher.
 * Owns three DeviceThreads (DM160, MS7504, CCD).
 * Accepts high-level requests and enqueues DeviceCommands.
 * Forwards results via signals.
 */
class SpectralDevices : public QObject
{
    Q_OBJECT
public:
    explicit SpectralDevices(QObject *parent = nullptr);
    ~SpectralDevices();

    void setDeviceSettings(DeviceState* ptr);

    void startThreads();
    void stopThreads();

public slots:
    void setAll(const QString& device);
    void setWL(const QString& device, double wl, int grat = 0);
    void acquire();
    void read(const QString& device);
    void initCCD();
    void abortAll();

signals:
    void commandFinished(const QString& device, quint64 id, bool success, const QString& description);
    void frameReady(const QVector<quint16>& buffer);
    void writeToLog(const QString& str);
    void error(const QString& message);

private slots:
    void onCommandFinished(quint64 id, bool success, const QString& description);
    void onFrameReady(const QVector<quint16>& buffer);
    void onDeviceLog(const QString& str);
    void onDeviceError(const QString& message);

private:
    DeviceThread* threadFor(const QString& device) const;

    DeviceThread* m_dm160 = nullptr;
    DeviceThread* m_ms7504 = nullptr;
    DeviceThread* m_ccd = nullptr;

    DeviceState* m_state = nullptr;
};

#endif // SPECTRALDEVICES_H
