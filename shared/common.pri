QT += widgets network
CONFIG += c++14
CONFIG -= debug_and_release
INCLUDEPATH += $$PWD
DESTDIR = $$OUT_PWD/../bin
HEADERS += $$PWD/wire.h
SOURCES += $$PWD/wire.cpp
win32-g++: QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
HEADERS += $$PWD/style.h
