# Paquetage services — CompteService, TransactionService, CategorieService, BudgetService, ResetService, ConvertisseurDevises…
# Responsable(s) : A, B et C
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/compte.h
#   SOURCES += $$PWD/compte.cpp

SOURCES += \
    $$PWD/codepinservice.cpp \
    $$PWD/compteservice.cpp \
    $$PWD/recurrenceservice.cpp \
    $$PWD/sauvegardeservice.cpp \
    $$PWD/transactionservice.cpp \
    $$PWD/virementservice.cpp \
    $$PWD/objectifservice.cpp \
    $$PWD/cataloguedevises.cpp \
    $$PWD/convertisseurdevises.cpp

HEADERS += \
    $$PWD/codepinservice.h \
    $$PWD/compteservice.h \
    $$PWD/recurrenceservice.h \
    $$PWD/sauvegardeservice.h \
    $$PWD/transactionservice.h \
    $$PWD/virementservice.h \
    $$PWD/objectifservice.h \
    $$PWD/cataloguedevises.h \
    $$PWD/convertisseurdevises.h

# Partie C — services catégories et budgets
INCLUDEPATH += \
    $$PWD \
    $$PWD/../core \
    $$PWD/../data \
    $$PWD/../models

HEADERS += \
    $$PWD/budgetservice.h \
    $$PWD/categorieservice.h

SOURCES += \
    $$PWD/budgetservice.cpp \
    $$PWD/categorieservice.cpp
