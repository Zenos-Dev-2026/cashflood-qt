# Paquetage ui — MainWindow, PageBase, pages, dialogues, widgets, modèles Qt, thème
# Responsable : D (MainWindow, PageBase, PageParametres, ThemeManager) ; B et C pour leurs pages et dialogues
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/pages/pagecomptes.h
#   SOURCES += $$PWD/pages/pagecomptes.cpp

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/applicationcashflood.h \
    $$PWD/theme/thememanager.h \
    $$PWD/theme/iconesnavigation.h \
    $$PWD/widgets/carteindicateur.h \
    $$PWD/widgets/visiteguidee.h \
    $$PWD/pages/pageparametres.h \
    $$PWD/pages/pagerecurrences.h \
    $$PWD/pages/pageobjectifs.h \
    $$PWD/pages/pagebourse.h \
    $$PWD/widgets/graphiqueprojection.h \
    $$PWD/dialogs/dialogueinstrument.h \
    $$PWD/widgets/carteobjectif.h \
    $$PWD/dialogs/dialogueobjectif.h \
    $$PWD/dialogs/dialoguedevises.h \
    $$PWD/dialogs/dialoguerecurrence.h \
    $$PWD/dialogs/dialogueverrouillage.h \
    $$PWD/dialogs/dialoguecodepin.h \
    $$PWD/dialogs/dialoguevirement.h \
    $$PWD/dialogs/dialoguevirements.h \
    $$PWD/pagebase.h \
    $$PWD/dialogs/dialoguebase.h \
    $$PWD/dialogs/dialoguecompte.h \
    $$PWD/dialogs/dialoguetransaction.h \
    $$PWD/pages/pagecomptes.h \
    $$PWD/pages/pagetransactions.h

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/applicationcashflood.cpp \
    $$PWD/theme/thememanager.cpp \
    $$PWD/theme/iconesnavigation.cpp \
    $$PWD/widgets/carteindicateur.cpp \
    $$PWD/widgets/visiteguidee.cpp \
    $$PWD/pages/pageparametres.cpp \
    $$PWD/pages/pagerecurrences.cpp \
    $$PWD/pages/pageobjectifs.cpp \
    $$PWD/pages/pagebourse.cpp \
    $$PWD/widgets/graphiqueprojection.cpp \
    $$PWD/dialogs/dialogueinstrument.cpp \
    $$PWD/widgets/carteobjectif.cpp \
    $$PWD/dialogs/dialogueobjectif.cpp \
    $$PWD/dialogs/dialoguedevises.cpp \
    $$PWD/dialogs/dialoguerecurrence.cpp \
    $$PWD/dialogs/dialogueverrouillage.cpp \
    $$PWD/dialogs/dialoguecodepin.cpp \
    $$PWD/dialogs/dialoguevirement.cpp \
    $$PWD/dialogs/dialoguevirements.cpp \
    $$PWD/dialogs/dialoguebase.cpp \
    $$PWD/dialogs/dialoguecompte.cpp \
    $$PWD/dialogs/dialoguetransaction.cpp \
    $$PWD/pages/pagecomptes.cpp \
    $$PWD/pages/pagetransactions.cpp


# Partie C — pages, dialogues et widgets (le bonus Qt Charts reste séparé)
INCLUDEPATH += \
    $$PWD \
    $$PWD/dialogs \
    $$PWD/pages \
    $$PWD/widgets \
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
    $$PWD/widgets/panneaurecherche.h \
    $$PWD/widgets/messagetablevide.h

SOURCES += \
    $$PWD/dialogs/dialoguebudget.cpp \
    $$PWD/dialogs/dialoguecategorie.cpp \
    $$PWD/pages/pagebudgets.cpp \
    $$PWD/pages/pagecategories.cpp \
    $$PWD/widgets/cartebudget.cpp \
    $$PWD/widgets/panneaurecherche.cpp \
    $$PWD/widgets/messagetablevide.cpp

# Bonus C : tableau de bord Qt Charts, inclus par Cashflood.pro via src/bonus_c.pri
