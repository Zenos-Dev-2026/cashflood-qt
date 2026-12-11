# Test de fumee de l'interface : construit la vraie MainWindow sur une base
# temporaire, parcourt toutes les pages, change de theme et de taille.
# A lancer sans affichage :
#
#   qmake tests/tst_interface.pro && mingw32-make && debug/tst_interface.exe -platform offscreen

QT += core gui widgets sql network testlib
CONFIG += c++17 console testcase warn_on
CONFIG -= app_bundle

TARGET = tst_interface
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src

include(../src/core/core.pri)
include(../src/models/models.pri)
include(../src/data/data.pri)
include(../src/services/services.pri)
include(../src/export/export.pri)
include(../src/bourse/bourse.pri)
include(../src/ui/ui.pri)
include(../src/bonus_c.pri)

RESOURCES += ../resources/resources.qrc

SOURCES += tst_interface.cpp
