# Paquetage models — Compte, Transaction, Revenu, Depense, Categorie, Budget, Devise, Montant, FiltreTransaction, TransactionFactory
# Responsable(s) : B et C
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/compte.h
#   SOURCES += $$PWD/compte.cpp

SOURCES += \
    $$PWD/compte.cpp \
    $$PWD/depense.cpp \
    $$PWD/recurrence.cpp \
    $$PWD/revenu.cpp \
    $$PWD/transaction.cpp \
    $$PWD/transactionfactory.cpp \
    $$PWD/virement.cpp \
    $$PWD/objectifepargne.cpp \
    $$PWD/devise.cpp

HEADERS += \
    $$PWD/compte.h \
    $$PWD/depense.h \
    $$PWD/recurrence.h \
    $$PWD/revenu.h \
    $$PWD/transaction.h \
    $$PWD/transactionfactory.h \
    $$PWD/virement.h \
    $$PWD/objectifepargne.h \
    $$PWD/devise.h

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
