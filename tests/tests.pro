TEMPLATE = app
TARGET = LockerTests
include(../shared/common.pri)
QT += testlib sql
CONFIG += console
SOURCES += tests.cpp
