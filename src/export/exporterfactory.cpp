#include "export/exporterfactory.h"

#include "export/csvexporter.h"
#include "export/jsonexporter.h"
#include "export/xmlexporter.h"

std::unique_ptr<IExporter> ExporterFactory::creer(const QString &extension)
{
    const QString ext = extension.toLower();
    if (ext == QStringLiteral("csv")) {
        return std::make_unique<CsvExporter>();
    }
    if (ext == QStringLiteral("json")) {
        return std::make_unique<JsonExporter>();
    }
    if (ext == QStringLiteral("xml")) {
        return std::make_unique<XmlExporter>();
    }
    return nullptr;
}

QString ExporterFactory::filtresFichiers()
{
    return QStringLiteral("CSV (*.csv);;JSON (*.json);;XML (*.xml)");
}
