#ifndef EXPORTERFACTORY_H
#define EXPORTERFACTORY_H

#include "export/iexporter.h"

#include <QStringList>

#include <memory>

/**
 * @brief Fabrique des exporteurs (pattern Factory) : cree le bon IExporter
 * a partir d'une extension (csv, json, xml).
 */
class ExporterFactory final
{
public:
    /** @brief Exporteur correspondant a l'extension, ou nullptr si elle est inconnue. */
    static std::unique_ptr<IExporter> creer(const QString &extension);

    /** @brief Filtres pour la boite « Enregistrer sous » : « CSV (*.csv);;JSON (*.json);;... ». */
    static QString filtresFichiers();

    ExporterFactory() = delete;
};

#endif // EXPORTERFACTORY_H
