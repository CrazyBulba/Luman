#include "hardwareconfig.h"

#include <QSettings>
#include <QFile>
#include <QDebug>

HardwareConfig& HardwareConfig::instance()
{
    static HardwareConfig inst;
    return inst;
}

QString HardwareConfig::canonical(const QString& name)
{
    const QString u = name.trimmed().toUpper();
    if (u == "DM" || u == "DM160" || u == "DM160M")
        return QStringLiteral("DM160");
    if (u == "MS" || u == "MS7504" || u == "MS7504I")
        return QStringLiteral("MS7504");
    return name.trimmed();
}

bool HardwareConfig::load(const QString& path)
{
    m_loaded = false;
    m_error.clear();
    m_devices.clear();
    m_path = path;

    if (!QFile::exists(path)) {
        m_error = QStringLiteral("Hardware config file not found: %1").arg(path);
        qWarning() << m_error;
        return false;
    }

    QSettings ini(path, QSettings::IniFormat);
    ini.setIniCodec("UTF-8");

    const QStringList groups = ini.childGroups();
    if (groups.isEmpty()) {
        m_error = QStringLiteral("Hardware config has no device groups: %1").arg(path);
        qWarning() << m_error;
        return false;
    }

    for (const QString& group : groups) {
        const QString dev = canonical(group);
        ini.beginGroup(group);

        DeviceCfg cfg;

        const int gCount = ini.value(QStringLiteral("GratingCount"), 0).toInt();
        for (int i = 1; i <= gCount; ++i) {
            const QString key = QStringLiteral("Grating%1").arg(i);
            QString label = ini.value(key).toString().trimmed();

            // Optional separate fields: Grating1Lines=1200 / Grating1Blaze=500
            if (label.isEmpty()) {
                const QString lines = ini.value(QStringLiteral("Grating%1Lines").arg(i)).toString().trimmed();
                const QString blaze = ini.value(QStringLiteral("Grating%1Blaze").arg(i)).toString().trimmed();
                if (!lines.isEmpty() && !blaze.isEmpty())
                    label = QStringLiteral("%1/%2").arg(lines, blaze);
                else if (!lines.isEmpty())
                    label = lines;
            }

            if (label.isEmpty())
                label = QStringLiteral("Grating %1").arg(i);

            cfg.gratings << label;
        }

        const int fCount = ini.value(QStringLiteral("FilterCount"), 0).toInt();
        for (int i = 1; i <= fCount; ++i) {
            const QString key = QStringLiteral("Filter%1").arg(i);
            QString label = ini.value(key).toString().trimmed();
            if (label.isEmpty())
                label = QStringLiteral("Filter %1").arg(i);
            cfg.filters << label;
        }

        const int mCount = ini.value(QStringLiteral("ExitMirrorCount"), 0).toInt();
        for (int i = 1; i <= mCount; ++i) {
            const QString key = QStringLiteral("ExitMirror%1").arg(i);
            QString label = ini.value(key).toString().trimmed();
            if (label.isEmpty())
                label = QStringLiteral("Exit %1").arg(i);
            cfg.exitMirrors << label;
        }

        ini.endGroup();

        if (!cfg.gratings.isEmpty() || !cfg.filters.isEmpty() || !cfg.exitMirrors.isEmpty())
            m_devices.insert(dev, cfg);
    }

    if (m_devices.isEmpty()) {
        m_error = QStringLiteral("Hardware config contains no usable device sections: %1").arg(path);
        qWarning() << m_error;
        return false;
    }

    m_loaded = true;
    qDebug() << "HardwareConfig loaded from" << path << "devices:" << m_devices.keys();
    for (auto it = m_devices.constBegin(); it != m_devices.constEnd(); ++it) {
        qDebug() << "  " << it.key()
                 << "gratings:" << it.value().gratings
                 << "filters:" << it.value().filters;
    }
    return true;
}

QStringList HardwareConfig::devices() const
{
    return m_devices.keys();
}

QStringList HardwareConfig::gratings(const QString& device) const
{
    return m_devices.value(canonical(device)).gratings;
}

QStringList HardwareConfig::filters(const QString& device) const
{
    return m_devices.value(canonical(device)).filters;
}

QStringList HardwareConfig::exitMirrors(const QString& device) const
{
    return m_devices.value(canonical(device)).exitMirrors;
}

int HardwareConfig::gratingCount(const QString& device) const
{
    return gratings(device).size();
}

int HardwareConfig::filterCount(const QString& device) const
{
    return filters(device).size();
}

int HardwareConfig::exitMirrorCount(const QString& device) const
{
    return exitMirrors(device).size();
}
