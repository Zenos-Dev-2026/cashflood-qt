# Tests unitaires du paquetage export (CSV / JSON / XML) et de l'import CSV.
# Compile directement les sources de src/export : aucune dependance a la base
# ni a l'interface graphique.
#
#   qmake tests/tst_export.pro && mingw32-make && debug/tst_export.exe

QT = core testlib
CONFIG += c++17 console testcase warn_on
CONFIG -= app_bundle

TARGET = tst_export
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SRC = $$PWD/../src
INCLUDEPATH += $$SRC $$SRC/core

HEADERS += \
    $$SRC/core/cashfloodexception.h \
    $$SRC/core/exportexception.h \
    $$SRC/core/types.h \
    $$SRC/export/ligneexport.h \
    $$SRC/export/iexporter.h \
    $$SRC/export/csvexporter.h \
    $$SRC/export/jsonexporter.h \
    $$SRC/export/xmlexporter.h \
    $$SRC/export/exporterfactory.h \
    $$SRC/export/importeurcsv.h

SOURCES += \
    tst_export.cpp \
    $$SRC/export/csvexporter.cpp \
    $$SRC/export/jsonexporter.cpp \
    $$SRC/export/xmlexporter.cpp \
    $$SRC/export/exporterfactory.cpp \
    $$SRC/export/importeurcsv.cpp
