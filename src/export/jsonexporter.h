#ifndef JSONEXPORTER_H
#define JSONEXPORTER_H

#include "export/iexporter.h"

/** @brief Export JSON : un objet par transaction, dans un tableau « transactions ». */
class JsonExporter final : public IExporter
{
public:
    QString nom() const override { return QStringLiteral("JSON"); }
    QString extension() const override { return QStringLiteral("json"); }
    void exporter(const QVector<LigneExport> &lignes, const QString &chemin) const override;
};

#endif // JSONEXPORTER_H
