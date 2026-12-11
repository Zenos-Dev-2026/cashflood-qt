#include "bourse/instrumentrepository.h"

#include <QObject>

QVector<std::shared_ptr<Instrument>> InstrumentRepository::trouverTous() const
{
    assurerTables();
    return SqlRepository<Instrument>::trouverTous();
}

std::shared_ptr<Instrument> InstrumentRepository::trouverParId(int id) const
{
    assurerTables();
    return SqlRepository<Instrument>::trouverParId(id);
}

void InstrumentRepository::sauvegarder(Instrument &entite)
{
    assurerTables();
    SqlRepository<Instrument>::sauvegarder(entite);
}

void InstrumentRepository::supprimer(int id)
{
    assurerTables();
    SqlRepository<Instrument>::supprimer(id);
}

void InstrumentRepository::assurerTables()
{
    QSqlQuery requete;
    const QStringList instructions{
        QStringLiteral("CREATE TABLE IF NOT EXISTS instruments ("
                       "id       INTEGER PRIMARY KEY AUTOINCREMENT,"
                       "symbole  TEXT NOT NULL UNIQUE COLLATE NOCASE,"
                       "nom      TEXT NOT NULL,"
                       "devise   TEXT NOT NULL);"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS cours ("
                       "instrument_id INTEGER NOT NULL REFERENCES instruments(id) ON DELETE CASCADE,"
                       "date          TEXT    NOT NULL,"
                       "cloture       REAL    NOT NULL CHECK (cloture > 0),"
                       "PRIMARY KEY (instrument_id, date));")};
    for (const QString &instruction : instructions) {
        if (!requete.exec(instruction)) {
            throw BaseDeDonneesException(QObject::tr("création des tables de la bourse"),
                                         requete.lastError().text());
        }
    }
}

QString InstrumentRepository::nomTable() const
{
    return QStringLiteral("instruments");
}

QString InstrumentRepository::nomEntite() const
{
    return QObject::tr("Titre");
}

QStringList InstrumentRepository::colonnes() const
{
    return {QStringLiteral("symbole"), QStringLiteral("nom"), QStringLiteral("devise")};
}

void InstrumentRepository::lierValeurs(QSqlQuery &requete, const Instrument &entite) const
{
    requete.addBindValue(entite.symbole());
    requete.addBindValue(entite.nom());
    requete.addBindValue(entite.devise());
}

std::shared_ptr<Instrument> InstrumentRepository::versEntite(const QSqlRecord &ligne) const
{
    return std::make_shared<Instrument>(ligne.value(QStringLiteral("id")).toInt(),
                                        ligne.value(QStringLiteral("symbole")).toString(),
                                        ligne.value(QStringLiteral("nom")).toString(),
                                        ligne.value(QStringLiteral("devise")).toString());
}
