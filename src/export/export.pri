# Paquetage export — import / export des transactions (bonus de l'enonce)
# IExporter (Strategy) -> CsvExporter, JsonExporter, XmlExporter ; ExporterFactory (Factory) ; ImporteurCsv

HEADERS += \
    $$PWD/ligneexport.h \
    $$PWD/iexporter.h \
    $$PWD/csvexporter.h \
    $$PWD/jsonexporter.h \
    $$PWD/xmlexporter.h \
    $$PWD/exporterfactory.h \
    $$PWD/importeurcsv.h

SOURCES += \
    $$PWD/csvexporter.cpp \
    $$PWD/jsonexporter.cpp \
    $$PWD/xmlexporter.cpp \
    $$PWD/exporterfactory.cpp \
    $$PWD/importeurcsv.cpp
