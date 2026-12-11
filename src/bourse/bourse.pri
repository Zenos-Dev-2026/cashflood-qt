# Module Bourse (bonus) : suivi de titres, projections Monte Carlo, plan d'investissement.
# Le coeur de calcul (simulateurmontecarlo) n'utilise que la bibliotheque standard C++.
QT += network

HEADERS += \
    $$PWD/pointcours.h \
    $$PWD/instrument.h \
    $$PWD/instrumentrepository.h \
    $$PWD/coursrepository.h \
    $$PWD/importeurcours.h \
    $$PWD/telechargeurcours.h \
    $$PWD/simulateurmontecarlo.h \
    $$PWD/analysetitre.h \
    $$PWD/conseillerinvestissement.h \
    $$PWD/bourseservice.h

SOURCES += \
    $$PWD/instrument.cpp \
    $$PWD/instrumentrepository.cpp \
    $$PWD/coursrepository.cpp \
    $$PWD/importeurcours.cpp \
    $$PWD/telechargeurcours.cpp \
    $$PWD/simulateurmontecarlo.cpp \
    $$PWD/analysetitre.cpp \
    $$PWD/conseillerinvestissement.cpp \
    $$PWD/bourseservice.cpp
