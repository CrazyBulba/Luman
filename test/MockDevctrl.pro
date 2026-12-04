TEMPLATE = lib
CONFIG += dll c++17
TARGET = MockDevctrl

# 32-bit, как основной проект
QMAKE_CFLAGS += -m32
QMAKE_CXXFLAGS += -m32
QMAKE_LFLAGS += -m32

SOURCES += MockDevCtrlDll.cpp
HEADERS += MockDevCtrlDll.h

# Qt нужен только для qDebug и QThread
QT += core
