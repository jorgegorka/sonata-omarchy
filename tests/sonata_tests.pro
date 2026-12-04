QT += core gui quick quickcontrols2 testlib dbus
CONFIG += c++17 testcase
TARGET = sonata_tests
TEMPLATE = app

INCLUDEPATH += ../src
DEFINES += SONATA_SOURCE=\\\"$$PWD/..\\\"

HEADERS += ../src/backend.h ../src/theme.h ../src/translator.h
SOURCES += sonata_tests.cpp ../src/backend.cpp ../src/theme.cpp ../src/translator.cpp
