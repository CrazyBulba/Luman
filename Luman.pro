QT       += core gui serialport widgets printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
QMAKE_CFLAGS += -m32
QMAKE_CXXFLAGS += -m32
QMAKE_LFLAGS += -m32

# Для сборки мок-библиотеки раскомментируй строку ниже
# CONFIG += mock_devices

# ICMP-пинг + SetupAPI для порядка COM-портов
LIBS += -lws2_32 -liphlpapi -lsetupapi -ladvapi32

SOURCES += \
    ccd/ccd_hs101.cpp \
    comportindex.cpp \
    devctrl/devctrl.cpp \
    devicethread.cpp \
    devicestate.cpp \
    hardwareconfig.cpp \
    guiutils.cpp \
    logwindow.cpp \
    main.cpp \
    mainwindow.cpp \
    measengine.cpp \
    paramconv.cpp \
    spectraldevices.cpp \
    viewer/SpectrumView.cpp \
    viewer/qcustomplot.cpp

HEADERS += \
    ccd/ccd_constants.h \
    ccd/ccd_errors.h \
    ccd/ccd_hs101.h \
    ccd/ccd_structures.h \
    comportindex.h \
    devctrl/devctrl.h \
    devctrl/devctrl_GetIndex.h \
    devctrl/devctrl_constants.h \
    devicecommand.h \
    devicethread.h \
    devicestate.h \
    dllresolve.h \
    guiutils.h \
    hardwareconfig.h \
    logwindow.h \
    mainwindow.h \
    measengine.h \
    paramconv.h \
    spectraldevices.h \
    viewer/SpectrumView.h \
    viewer/qcustomplot.h

# Мок-библиотека (собирается отдельно или подключается при необходимости)
mock_devices {
    SOURCES += test/MockDevCtrlDll.cpp
    HEADERS += test/MockDevCtrlDll.h
    DEFINES += USE_MOCK_DEVICES
}

FORMS += \
    logwindow.ui \
    mainwindow.ui \
    viewer/SpectrumView.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    Resources/DesignText.txt \
    hardware.ini.example \
    test/MockDevCtrlDll.h \
    test/MockDevCtrlDll.cpp
