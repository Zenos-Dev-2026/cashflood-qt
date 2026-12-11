#include "export/xmlexporter.h"

#include "core/exportexception.h"

#include <QFile>
#include <QObject>
#include <QXmlStreamWriter>

void XmlExporter::exporter(const QVector<LigneExport> &lignes, const QString &chemin) const
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        throw ExportException(QObject::tr("Impossible d'écrire le fichier %1 : %2")
                                  .arg(chemin, fichier.errorString()));
    }

    QXmlStreamWriter xml(&fichier);
    xml.setAutoFormatting(true);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("transactions"));
    xml.writeAttribute(QStringLiteral("application"), QStringLiteral("Cashflood"));
    xml.writeAttribute(QStringLiteral("devise"), QStringLiteral("FCFA"));
    for (const LigneExport &ligne : lignes) {
        xml.writeStartElement(QStringLiteral("transaction"));
        xml.writeAttribute(QStringLiteral("type"), ligne.texteType());
        xml.writeTextElement(QStringLiteral("date"), ligne.date.toString(Qt::ISODate));
        xml.writeTextElement(QStringLiteral("libelle"), ligne.libelle);
        xml.writeTextElement(QStringLiteral("compte"), ligne.compte);
        xml.writeTextElement(QStringLiteral("categorie"), ligne.categorie);
        xml.writeTextElement(QStringLiteral("montant"), QString::number(ligne.montant));
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndDocument();
}
