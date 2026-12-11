# Batterie de tests "de A a Z" de la logique metier de Ca$hfl00d :
# modeles, base SQLite reelle (fichier temporaire), repositories, services,
# devises, code PIN, sauvegarde/restauration, rapport PDF et module bourse.
#
# Reprend les .pri du projet (sauf l'interface) : les tests compilent
# exactement les memes sources que l'application.
#
#   qmake tests/tst_metier.pro && mingw32-make && debug/tst_metier.exe -platform offscreen

QT = core gui sql network testlib
CONFIG += c++17 console testcase warn_on
CONFIG -= app_bundle

TARGET = tst_metier
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/../src

include(../src/core/core.pri)
include(../src/models/models.pri)
include(../src/data/data.pri)
include(../src/services/services.pri)
include(../src/export/export.pri)
include(../src/bourse/bourse.pri)

SOURCES += tst_metier.cpp
