QT += widgets xml
CONFIG += c++11
msvc: QMAKE_CXXFLAGS += /utf-8
TEMPLATE = app
TARGET = lab3_4_sem2
SOURCES += main.cpp mainwindow.cpp documentedit.cpp syntax.cpp
HEADERS += mainwindow.h documentedit.h syntax.h
RESOURCES += editor.qrc
