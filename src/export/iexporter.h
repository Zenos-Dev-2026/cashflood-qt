#ifndef IEXPORTER_H
#define IEXPORTER_H

#include "export/ligneexport.h"

#include <QString>
#include <QVector>

/**
 * @brief Interface commune a tous les formats d'export (pattern Strategy).
 *
 * L'appelant manipule un IExporter sans connaitre le format : ajouter un
 * nouveau format revient a ecrire une nouvelle classe, sans toucher au reste.
 */
class IExporter
{
public:
    virtual ~IExporter() = default;

    /** @brief Nom affiche du format (ex. « CSV »). */
    virtual QString nom() const = 0;
    /** @brief Extension de fichier, sans le point (ex. « csv »). */
    virtual QString extension() const = 0;
    /**
     * @brief Ecrit les lignes dans le fichier.
     * @throw ExportException si le fichier ne peut pas etre ecrit.
     */
    virtual void exporter(const QVector<LigneExport> &lignes, const QString &chemin) const = 0;
};

#endif // IEXPORTER_H
