# Partie C — bonus : tableau de bord et graphiques Qt Charts.
#
# Le bonus est totalement isole : ajouter include(src/bonus_c.pri) dans
# Cashflood.pro (ou dans src/ui/ui.pri) l'active. Ne l'inclure qu'apres avoir
# verifie que le module Qt Charts est installe sur toutes les machines.
# Si Qt Charts est absent, le module est detecte automatiquement et le bonus
# est ignore, sans erreur de compilation. La macro CASHFLOOD_QT_CHARTS permet
# a MainWindow de n'instancier la page que lorsque le bonus est actif.

qtHaveModule(charts) {
    QT += charts
    DEFINES += CASHFLOOD_QT_CHARTS

    INCLUDEPATH += $$PWD/ui/pages

    HEADERS += $$PWD/ui/pages/pagetableaudebord.h
    SOURCES += $$PWD/ui/pages/pagetableaudebord.cpp
} else {
    message("Qt Charts absent : le bonus PageTableauDeBord est desactive.")
}
