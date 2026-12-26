#ifndef HARDWARECONFIG_H
#define HARDWARECONFIG_H

#include <QString>
#include <QStringList>
#include <QMap>

/**
 * Hardware configuration loaded from INI file next to the executable.
 *
 * Describes available positions (gratings, filters, exit mirrors) so that
 * GUI widgets are filled only with valid choices and later command checks
 * can use the same source.
 *
 * Expected file: hardware.ini (or path passed to load()).
 *
 * Example:
 * [MS7504]
 * GratingCount=4
 * Grating1=2400 l/mm, blaze 270 nm
 * ...
 * FilterCount=8
 * Filter1=Open / 0-360 nm
 * ...
 * ExitMirrorCount=2
 * ExitMirror1=Exit 1 (Slit S2)
 * ExitMirror2=Exit 2 (CCD)
 */
class HardwareConfig
{
public:
    static HardwareConfig& instance();

    // Load from path. Returns true on success.
    bool load(const QString& path);

    bool isLoaded() const { return m_loaded; }
    QString loadedPath() const { return m_path; }
    QString errorString() const { return m_error; }

    // Device names as used in the program: "DM160", "MS7504"
    QStringList devices() const;

    QStringList gratings(const QString& device) const;
    QStringList filters(const QString& device) const;
    QStringList exitMirrors(const QString& device) const;

    int gratingCount(const QString& device) const;
    int filterCount(const QString& device) const;
    int exitMirrorCount(const QString& device) const;

private:
    HardwareConfig() = default;

    struct DeviceCfg {
        QStringList gratings;
        QStringList filters;
        QStringList exitMirrors;
    };

    bool m_loaded = false;
    QString m_path;
    QString m_error;
    QMap<QString, DeviceCfg> m_devices;

    static QString canonical(const QString& name);
};

#endif // HARDWARECONFIG_H
