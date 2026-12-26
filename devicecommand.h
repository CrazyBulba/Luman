#ifndef DEVICECOMMAND_H
#define DEVICECOMMAND_H

#include <QString>
#include <QVariantMap>
#include <functional>

/**
 * Command for device threads (Mono / CCD).
 *
 * Used by SpectralDevices (orchestrator) to enqueue high-level operations
 * that must execute in the device thread without blocking the UI.
 */
struct DeviceCommand
{
    enum class Type {
        SetAll,
        Read,
        SetWL,
        WaitForDevice,
        AcquireFrame,
        Init,
        Free,
        Custom
    };

    Type type = Type::Custom;
    QString device;                 // "DM160", "MS7504", "HS101"
    QVariantMap params;             // key-value payload
    std::function<void()> action;   // optional lambda for custom work (executed in device thread)
    int timeoutMs = 30000;
    QString description;            // for logging

    DeviceCommand() = default;

    static DeviceCommand setAll(const QString& dev, const QVariantMap& p) {
        DeviceCommand c;
        c.type = Type::SetAll;
        c.device = dev;
        c.params = p;
        c.description = QString("setAll %1").arg(dev);
        return c;
    }

    static DeviceCommand read(const QString& dev) {
        DeviceCommand c;
        c.type = Type::Read;
        c.device = dev;
        c.description = QString("read %1").arg(dev);
        return c;
    }

    static DeviceCommand wait(const QString& dev, int timeout = 30000) {
        DeviceCommand c;
        c.type = Type::WaitForDevice;
        c.device = dev;
        c.timeoutMs = timeout;
        c.description = QString("wait %1").arg(dev);
        return c;
    }
};

#endif // DEVICECOMMAND_H
