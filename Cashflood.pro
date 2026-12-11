# Ca$hfl00d — gestion de finances personnelles (épreuve pratique Qt 2026-2027)
# Qt 5.12.12, qmake. Seul D modifie ce fichier : chacun ajoute ses classes dans le .pri de son dossier.

QT += core gui widgets sql
# Qt Charts (tableau de bord, bonus) : ajouté automatiquement par src/bonus_c.pri
# si le module est installé ; sinon la page est simplement absente.

TARGET = Cashflood
TEMPLATE = app
CONFIG += c++17 warn_on

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += $$PWD/src

include(src/core/core.pri)
include(src/models/models.pri)
include(src/data/data.pri)
include(src/services/services.pri)
include(src/export/export.pri)
include(src/bourse/bourse.pri)
include(src/ui/ui.pri)
include(src/bonus_c.pri)

SOURCES += main.cpp

RESOURCES += resources/resources.qrc
