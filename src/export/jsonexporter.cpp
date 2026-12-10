#include "export/jsonexporter.h"

#include "core/exportexception.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>

void JsonExporter::exporter(const QVector<LigneExport> &lignes, const QString &chemin) const
{
    QJsonArray transactions;
    for (const LigneExport &ligne : lignes) {
        QJsonObject objet;
        objet.insert(QStringLiteral("date"), ligne.date.toString(Qt::ISODate));
        objet.insert(QStringLiteral("libelle"), ligne.libelle);
        objet.insert(QStringLiteral("compte"), ligne.compte);
        objet.insert(QStringLiteral("categorie"), ligne.categorie);
        objet.insert(QStringLiteral("type"), ligne.texteType());
        objet.insert(QStringLiteral("montant"), static_cast<double>(ligne.montant));
        transactions.append(objet);
    }

    QJsonObject racine;
    racine.insert(QStringLiteral("application"), QStringLiteral("Cashflood"));
    racine.insert(QStringLiteral("exporteLe"), QDateTime::currentDateTime().toString(Qt::ISODate));
    racine.insert(QStringLiteral("devise"), QStringLiteral("FCFA"));
    racine.insert(QStringLiteral("transactions"), transactions);

    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        throw ExportException(QObject::tr("Impossible d'écrire le fichier %1 : %2")
                                  .arg(chemin, fichier.errorString()));
    }
    fichier.write(QJsonDocument(racine).toJson(QJsonDocument::Indented));
}
