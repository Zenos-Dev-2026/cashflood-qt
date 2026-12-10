#ifndef CSVEXPORTER_H
#define CSVEXPORTER_H

#include "export/iexporter.h"

#include <QStringList>

/**
 * @brief Export CSV : separateur « ; » et encodage UTF-8 avec BOM, pour
 * qu'Excel et LibreOffice ouvrent le fichier directement avec les accents.
 */
class CsvExporter final : public IExporter
{
public:
    QString nom() const override { return QStringLiteral("CSV"); }
    QString extension() const override { return QStringLiteral("csv"); }
    void exporter(const QVector<LigneExport> &lignes, const QString &chemin) const override;

    /** @brief En-tete commun a l'export et a l'import. */
    static QStringList colonnes();
    /** @brief Protege un champ (guillemets doubles) s'il contient « ; », « " » ou un retour a la ligne. */
    static QString proteger(const QString &champ);
};

#endif // CSVEXPORTER_H
