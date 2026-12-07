# Paquetage models — Compte, Transaction, Revenu, Depense, Categorie, Budget, Devise, Montant, FiltreTransaction, TransactionFactory
# Responsable(s) : B et C
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/compte.h
#   SOURCES += $$PWD/compte.cpp

HEADERS +=

SOURCES +=

# Partie C — catégories, budgets et recherche
INCLUDEPATH += $$PWD

HEADERS += \
    $$PWD/budget.h \
    $$PWD/categorie.h \
    $$PWD/filtretransaction.h

SOURCES += \
    $$PWD/budget.cpp \
    $$PWD/categorie.cpp \
    $$PWD/filtretransaction.cpp
