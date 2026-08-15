QT += testlib core gui qml quick quickcontrols2 dbus
CONFIG += c++17 release testcase
TARGET = tst_omaex
TEMPLATE = app

HEADERS += \
    ../src/backend.h \
    ../src/systemtheme.h

SOURCES += \
    tst_omaex.cpp \
    ../src/backend.cpp \
    ../src/systemtheme.cpp
