#ifndef XMLEXPORTER_H
#define XMLEXPORTER_H

#include "export/iexporter.h"

/** @brief Export XML : un element <transaction> par operation, sous <transactions>. */
class XmlExporter final : public IExporter
{
public:
    QString nom() const override { return QStringLiteral("XML"); }
    QString extension() const override { return QStringLiteral("xml"); }
    void exporter(const QVector<LigneExport> &lignes, const QString &chemin) const override;
};

#endif // XMLEXPORTER_H
