#ifndef SPECTRALDEVICES_H
#define SPECTRALDEVICES_H

#include "devctrl/devctrl.h"
#include "ccd/ccd_hs101.h"
#include <QObject>
#include <QLibrary>
#include "QVector"
#include <QString>
#include <windows.h>
#include <cstdint>
#include "QList"
#include "QVariantMap"
#include "devicestate.h"

class SpectralDevices : public QObject
{
    Q_OBJECT
public:
    explicit SpectralDevices(QObject *parent = nullptr);
    ~SpectralDevices();

    //settings
    void setDeviceSettings(DeviceState* ptr);

    bool load(QString deviceName, QString comPort, HWND hwnd);
    bool freeAllDevices();
    bool readAllDevices();
    //READ
    bool loadAll(HWND hwnd);
    bool readAll();
    void readFrame();
    bool setCurrWL(QString, int);

    void showWindow();
    //ccd
    bool initCCD();


    uint16_t ccdBuffer [1024];

    void setAll (const QString& device);
    bool read(const QString& device);



signals:
    void readAllDone(const QVariantMap& dm160_settings, const QVariantMap& ms7504_settings, const QVariantMap& hs101_settings);
    void writeToLog(const QString &str);

private slots:
    void onDeviceLog(const QString &str);

private:

    bool readAll_DM160();
    bool readAll_MS7504();
    bool readAll_HS101();

    bool setAll_DM160(const QVariantMap& s);
    bool setAll_MS7504(const QVariantMap& s);
    bool setAll_HS101(const QVariantMap& s);

    DevCtrl* dm160 = nullptr;
    DevCtrl* ms7504 = nullptr;
    CCD_HS101* hs101 = nullptr;

    DeviceState* deviceS = nullptr;


};

#endif // SPECTRALDEVICES_H
