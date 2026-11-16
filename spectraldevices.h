#ifndef SPECTRALDEVICES_H
#define SPECTRALDEVICES_H

#include "devctrl.h"
#include "ccd_hs101.h"
#include <QObject>
#include <QLibrary>
#include <QString>
#include <windows.h>
#include <cstdint>
#include "QList"


class SpectralDevices : public QObject
{
    Q_OBJECT
public:
    explicit SpectralDevices(QObject *parent = nullptr);
    ~SpectralDevices();

    bool load(QStringList listDevice, HWND hwnd);
    bool freeAllDevices();

    //ccd
    bool initCCD();

private:

    DevCtrl* dm160 = nullptr;
    DevCtrl* ms7504 = nullptr;

    CCD_HS101* hs101 = nullptr;


};

#endif // SPECTRALDEVICES_H
