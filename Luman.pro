QT       += core gui serialport widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
QMAKE_CFLAGS += -m32
QMAKE_CXXFLAGS += -m32
QMAKE_LFLAGS += -m32

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    ccd/ccd_hs101.cpp \
    devctrl/devctrl.cpp \
    devicestate.cpp \
    logwindow.cpp \
    main.cpp \
    mainwindow.cpp \
    spectraldevices.cpp \
    viewer/SpectrumView.cpp \
    viewer/qcustomplot.cpp

HEADERS += \
    ccd/ccd_constants.h \
    ccd/ccd_errors.h \
    ccd/ccd_hs101.h \
    ccd/ccd_structures.h \
    devctrl/devctrl.h \
    devctrl/devctrl_constants.h \
    devicestate.h \
    logwindow.h \
    mainwindow.h \
    spectraldevices.h \
    viewer/SpectrumView.h \
    viewer/qcustomplot.h

FORMS += \
    logwindow.ui \
    mainwindow.ui

#TRANSLATIONS += \
#    Luman_en_US.ts
#CONFIG += lrelease
#CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    Resources/DesignText.txt
