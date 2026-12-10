# Paquetage data — DatabaseManager, IRepository<T>, SqlRepository<T>, les 4 repositories
# Responsable(s) : A
# Ajouter une ligne par classe, par exemple :
#   HEADERS += $$PWD/compte.h
#   SOURCES += $$PWD/compte.cpp
QT +=sql
HEADERS += \
    $$PWD/budgetrepository.h \
    $$PWD/categorierepository.h \
    $$PWD/compterepository.h \
    $$PWD/databasemanager.h \
    $$PWD/irepository.h \
    $$PWD/repositorymemoire.h \
    $$PWD/sqlrepository.h \
    $$PWD/transactionrepository.h
SOURCES += \
        $$PWD/budgetrepository.cpp \
        $$PWD/categorierepository.cpp \
        $$PWD/compterepository.cpp \
        $$PWD/databasemanager.cpp \
        $$PWD/transactionrepository.cpp
INCLUDEPATH += $$PWD/.. \
               $$PWD
