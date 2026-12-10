QT += widgets xml
CONFIG += c++11
msvc: QMAKE_CXXFLAGS += /utf-8
TEMPLATE = app
TARGET = dz2_sem2
SOURCES += main.cpp mainwindow.cpp xmlmodel.cpp
HEADERS += mainwindow.h xmlmodel.h
