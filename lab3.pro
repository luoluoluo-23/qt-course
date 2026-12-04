QT       += core gui sql widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET    = lab3
TEMPLATE  = app
CONFIG   += c++11

SOURCES += main.cpp \
           idatabase.cpp \
           loginview.cpp \
           welcomeview.cpp \
           masterview.cpp \
           patientview.cpp \
           doctorview.cpp \
           departmentview.cpp \
           patienteditview.cpp \
        patientvalidator.cpp

HEADERS += idatabase.h \
           loginview.h \
           welcomeview.h \
           masterview.h \
           patientview.h \
           doctorview.h \
           departmentview.h \
           patienteditview.h \
        patientvalidator.h

FORMS   += loginview.ui \
           welcomeview.ui \
           masterview.ui \
           patientview.ui \
           doctorview.ui \
           departmentview.ui \
           patienteditview.ui

QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
