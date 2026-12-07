# Paquetage ui — MainWindow, PageBase, pages, dialogues, widgets, modèles Qt, thème
# Responsable : D (MainWindow, PageBase, PageParametres, ThemeManager) ; B et C pour leurs pages et dialogues
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/pages/pagecomptes.h
#   SOURCES += $$PWD/pages/pagecomptes.cpp

HEADERS += \
    $$PWD/mainwindow.h \
    $$PWD/pagebase.h \
    $$PWD/dialogs/dialoguebase.h \
    $$PWD/dialogs/dialoguecompte.h \
    $$PWD/dialogs/dialoguetransaction.h \
    $$PWD/pages/pagecomptes.h \
    $$PWD/pages/pagetransactions.h

SOURCES += \
    $$PWD/mainwindow.cpp \
    $$PWD/dialogs/dialoguebase.cpp \
    $$PWD/dialogs/dialoguecompte.cpp \
    $$PWD/dialogs/dialoguetransaction.cpp \
    $$PWD/pages/pagecomptes.cpp \
    $$PWD/pages/pagetransactions.cpp
