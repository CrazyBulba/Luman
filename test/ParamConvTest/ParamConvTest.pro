QT -= gui core
CONFIG += console c++17
CONFIG -= app_bundle

TARGET = ParamConvTest
TEMPLATE = app

INCLUDEPATH += $$PWD/../..

SOURCES += \
    main.cpp \
    $$PWD/../../paramconv.cpp

HEADERS += \
    $$PWD/../../paramconv.h \
    $$PWD/../../ccd/ccd_constants.h
