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
    ccd_hs101.cpp \
    devctrl.cpp \
    main.cpp \
    mainwindow.cpp \
    qcustomplot.cpp \
    spectraldevices.cpp

HEADERS += \
    ccd_hs101.h \
    devctrl.h \
    mainwindow.h \
    qcustomplot.h \
    spectraldevices.h

FORMS += \
    MainWindow2.ui \
    PL_Spectroscopy_MainWindow.ui \
    mainwindow.ui

#TRANSLATIONS += \
#    Luman_en_US.ts
#CONFIG += lrelease
#CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
