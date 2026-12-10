#include "export/csvexporter.h"

#include "core/exportexception.h"

#include <QFile>
#include <QObject>
#include <QStringList>
#include <QTextStream>

QStringList CsvExporter::colonnes()
{
    return {QStringLiteral("date"), QStringLiteral("libelle"), QStringLiteral("compte"),
            QStringLiteral("categorie"), QStringLiteral("type"), QStringLiteral("montant")};
}

QString CsvExporter::proteger(const QString &champ)
{
    if (!champ.contains(QLatin1Char(';')) && !champ.contains(QLatin1Char('"'))
            && !champ.contains(QLatin1Char('\n')) && !champ.contains(QLatin1Char('\r'))) {
        return champ;
    }
    QString protege = champ;
    protege.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QStringLiteral("\"%1\"").arg(protege);
}

void CsvExporter::exporter(const QVector<LigneExport> &lignes, const QString &chemin) const
{
    QFile fichier(chemin);
    if (!fichier.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        throw ExportException(QObject::tr("Impossible d'écrire le fichier %1 : %2")
                                  .arg(chemin, fichier.errorString()));
    }
    QTextStream flux(&fichier);
    flux.setCodec("UTF-8");
    flux.setGenerateByteOrderMark(true);

    flux << colonnes().join(QLatin1Char(';')) << '\n';
    for (const LigneExport &ligne : lignes) {
        const QStringList champs = {
            ligne.date.toString(Qt::ISODate), proteger(ligne.libelle), proteger(ligne.compte),
            proteger(ligne.categorie), ligne.texteType(), QString::number(ligne.montant)};
        flux << champs.join(QLatin1Char(';')) << '\n';
    }
}
