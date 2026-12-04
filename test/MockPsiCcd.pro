TEMPLATE = lib
CONFIG += dll c++17
TARGET = MockPsiCcd

QMAKE_CFLAGS += -m32
QMAKE_CXXFLAGS += -m32
QMAKE_LFLAGS += -m32

SOURCES += MockPsiCcd.cpp
HEADERS += MockPsiCcd.h

QT += core
