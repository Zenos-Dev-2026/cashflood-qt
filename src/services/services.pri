# Paquetage services — CompteService, TransactionService, CategorieService, BudgetService, ResetService, ConvertisseurDevises…
# Responsable(s) : A, B et C
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/compte.h
#   SOURCES += $$PWD/compte.cpp

SOURCES += \
    $$PWD/compteservice.cpp \
    $$PWD/transactionservice.cpp

HEADERS += \
    $$PWD/compteservice.h \
    $$PWD/transactionservice.h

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
