# Paquetage ui — MainWindow, PageBase, pages, dialogues, widgets, modèles Qt, thème
# Responsable : D (MainWindow, PageBase, PageParametres, ThemeManager) ; B et C pour leurs pages et dialogues
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/pages/pagecomptes.h
#   SOURCES += $$PWD/pages/pagecomptes.cpp

HEADERS += \
    $$PWD/mainwindow.h

SOURCES += \
    $$PWD/mainwindow.cpp

# Partie C — pages, dialogues et widgets (le bonus Qt Charts reste séparé)
INCLUDEPATH += \
    $$PWD \
    $$PWD/../core \
    $$PWD/../data \
    $$PWD/../models \
    $$PWD/../services

HEADERS += \
    $$PWD/dialogs/dialoguebudget.h \
    $$PWD/dialogs/dialoguecategorie.h \
    $$PWD/pages/pagebudgets.h \
    $$PWD/pages/pagecategories.h \
    $$PWD/widgets/cartebudget.h \
    $$PWD/widgets/panneaurecherche.h

SOURCES += \
    $$PWD/dialogs/dialoguebudget.cpp \
    $$PWD/dialogs/dialoguecategorie.cpp \
    $$PWD/pages/pagebudgets.cpp \
    $$PWD/pages/pagecategories.cpp \
    $$PWD/widgets/cartebudget.cpp \
    $$PWD/widgets/panneaurecherche.cpp

# Bonus C : tableau de bord Qt Charts. À activer par D après vérification du module
# sur toutes les machines : include($$PWD/../bonus_c.pri)
