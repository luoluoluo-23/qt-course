TEMPLATE = app
TARGET = LockerManager
include(../shared/common.pri)
QT += sql
SOURCES += main.cpp
HEADERS += hub.h
SOURCES += hub.cpp
HEADERS += store.h
SOURCES += store.cpp
HEADERS += controller.h
SOURCES += controller.cpp
SOURCES += reconcile.cpp
HEADERS += records.h
SOURCES += records.cpp
HEADERS += stats.h
SOURCES += stats.cpp
HEADERS += dashboard.h
