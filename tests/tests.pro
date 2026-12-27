TEMPLATE = app
TARGET = LockerTests
include(../shared/common.pri)
QT += testlib sql
CONFIG += console
SOURCES += tests.cpp
INCLUDEPATH += ../manager ../simulator
HEADERS += ../manager/hub.h ../simulator/peer.h
SOURCES += ../manager/hub.cpp ../simulator/peer.cpp
HEADERS += ../manager/store.h
SOURCES += ../manager/store.cpp
HEADERS += ../simulator/cabinet.h
SOURCES += ../simulator/cabinet.cpp
HEADERS += ../manager/controller.h
SOURCES += ../manager/controller.cpp
SOURCES += ../manager/reconcile.cpp
