#ifndef DEVICECOMMAND_H
#define DEVICECOMMAND_H

#include <QString>
#include <QVariantMap>
#include <functional>
#include <cstdint>
#include <algorithm>

// Upper bounds for blocking monochromator operations, ms (with margin).
// Placeholders: to be replaced with values loaded from hardware.ini.
struct MotionTimeouts {
    int grating = 60000;
    int filter = 30000;
    int slit = 15000;
    int mirror = 15000;
    int shutter = 5000;        // Open/CloseShutter
    int abortSettleMs = 300;   // pause after IsOperationFinished for ops it does not track
};
inline MotionTimeouts motionTimeouts;

// CCD blocking operations, ms. Init is fixed; Acquire = exposure + acquireMarginMs.
// Placeholders: to be replaced with values loaded from hardware.ini.
struct CcdTimeouts {
    int init = 60000;
    int setAll = 10000;
    int acquireFallback = 15000;
    int acquireMarginMs = 5000;
};
inline CcdTimeouts ccdTimeouts;

// Background health probe, run only while a device is Ready. Values in ms.
// Placeholders: to be replaced with values loaded from hardware.ini.
struct PollConfig {
    int intervalMs = 3000;
    int timeoutMs = 3000;
};
inline PollConfig pollConfig;

/**
 * Command for a device thread (DM160 / MS7504 / CCD).
 *
 * SpectralDevices enqueues these; DeviceThread executes them in order
 * of priority (lower number = higher priority).
 */
struct DeviceCommand
{
    enum class Type {
        Abort = 0,
        Load,
        SetAll,
        SetWL,
        Wait,
        Read,
        Acquire,
        Init,
        ReadDispersion,
        Poll,
        Free,
        Custom
    };

    enum class Priority {
        Abort   = 0,
        High    = 1,
        Normal  = 2,
        Low     = 3
    };

    Type type = Type::Custom;
    Priority priority = Priority::Normal;
    QString device;                 // "DM160", "MS7504", "HS101"
    QVariantMap params;
    quint64 id = 0;
    int timeoutMs = 30000;
    QString description;
    std::function<void()> action;   // optional, runs in device thread

    DeviceCommand() = default;

    static DeviceCommand abortCmd() {
        DeviceCommand c;
        c.type = Type::Abort;
        c.priority = Priority::Abort;
        c.description = "Abort";
        return c;
    }

    static DeviceCommand load(const QString& dev, const QString& comPort, quintptr hwnd) {
        DeviceCommand c;
        c.type = Type::Load;
        c.device = dev;
        c.priority = Priority::High;
        c.params["comPort"] = comPort;
        c.params["hwnd"] = static_cast<qulonglong>(hwnd);
        c.description = QString("load %1 on %2").arg(dev, comPort);
        return c;
    }

    // Overall timeout for a SetAll: maximum of the individual motion timeouts
    // present in the map (not the sum). IsOperationFinished tracks one current
    // operation; waiting after each tracked call is done in DeviceThread.
    static int motionTimeoutMs(const QVariantMap& p) {
        int ms = 0;
        if (p.contains("GR") || p.contains("WL"))
            ms = std::max(ms, motionTimeouts.grating);
        if (p.contains("FLTR"))
            ms = std::max(ms, motionTimeouts.filter);
        if (p.contains("INSLIT1") || p.contains("OUTSLIT2") || p.contains("SLT1") || p.contains("SLT2"))
            ms = std::max(ms, motionTimeouts.slit);
        if (p.contains("Mirror") || p.contains("CURREXIT"))
            ms = std::max(ms, motionTimeouts.mirror);
        if (p.contains("SHTR1") || p.contains("SHTR2"))
            ms = std::max(ms, motionTimeouts.shutter);
        return ms;
    }

    static DeviceCommand setAll(const QString& dev, const QVariantMap& p, quint64 id = 0) {
        DeviceCommand c;
        c.type = Type::SetAll;
        c.device = dev;
        c.id = id;
        c.params = p;
        const int motion = motionTimeoutMs(p);
        if (motion > 0)
            c.timeoutMs = motion;
        else if (dev == "HS101")
            c.timeoutMs = ccdTimeouts.setAll;
        c.description = QString("setAll %1").arg(dev);
        return c;
    }

    static DeviceCommand setWL(const QString& dev, double wl, int grat = 0, quint64 id = 0) {
        DeviceCommand c;
        c.type = Type::SetWL;
        c.device = dev;
        c.id = id;
        c.params["WL"] = wl;
        c.params["GR"] = grat;
        c.timeoutMs = motionTimeouts.grating;
        c.description = QString("setWL %1 = %2").arg(dev).arg(wl);
        return c;
    }

    static DeviceCommand acquire(const QString& dev = "HS101", int timeoutMs = 15000, quint64 id = 0) {
        DeviceCommand c;
        c.type = Type::Acquire;
        c.device = dev;
        c.id = id;
        c.timeoutMs = timeoutMs;
        c.description = "acquire";
        return c;
    }

    static DeviceCommand read(const QString& dev) {
        DeviceCommand c;
        c.type = Type::Read;
        c.device = dev;
        c.description = QString("read %1").arg(dev);
        return c;
    }

    static DeviceCommand readDispersion(const QString& dev, int grat, quint64 id = 0) {
        DeviceCommand c;
        c.type = Type::ReadDispersion;
        c.device = dev;
        c.id = id;
        c.params["GR"] = grat;
        c.description = QString("read dispersion %1 grat %2").arg(dev).arg(grat);
        return c;
    }

    static DeviceCommand init(const QString& dev, int timeoutMs = 60000) {
        DeviceCommand c;
        c.type = Type::Init;
        c.device = dev;
        c.priority = Priority::High;
        c.timeoutMs = timeoutMs;
        c.description = QString("init %1").arg(dev);
        return c;
    }
};

#endif // DEVICECOMMAND_H
