#include "bourse/coursrepository.h"

#include "bourse/instrumentrepository.h"
#include "core/basededonneesexception.h"
#include "data/databasemanager.h"

#include <QObject>
#include <QVariant>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>

SerieCours CoursRepository::cours(int instrumentId) const
{
    InstrumentRepository::assurerTables();
    SerieCours serie;
    QSqlQuery requete;
    requete.prepare(QStringLiteral(
        "SELECT date, cloture FROM cours WHERE instrument_id = ? ORDER BY date"));
    requete.addBindValue(instrumentId);
    if (!requete.exec()) {
        throw BaseDeDonneesException(QObject::tr("lecture des cours"), requete.lastError().text());
    }
    while (requete.next()) {
        const PointCours point(QDate::fromString(requete.value(0).toString(), Qt::ISODate),
                               requete.value(1).toDouble());
        if (point.estValide()) {
            serie.append(point);
        }
    }
    return serie;
}

int CoursRepository::enregistrer(int instrumentId, const SerieCours &points)
{
    InstrumentRepository::assurerTables();
    DatabaseManager &base = DatabaseManager::instance();
    bool validationLancee = false;
    int ecrits = 0;
    try {
        base.commencerTransaction();
        QSqlQuery requete;
        requete.prepare(QStringLiteral(
            "INSERT OR REPLACE INTO cours (instrument_id, date, cloture) VALUES (?, ?, ?)"));
        for (const PointCours &point : points) {
            if (!point.estValide()) {
                continue;
            }
            requete.bindValue(0, instrumentId);
            requete.bindValue(1, point.date().toString(Qt::ISODate));
            requete.bindValue(2, point.cloture());
            if (!requete.exec()) {
                throw BaseDeDonneesException(QObject::tr("enregistrement des cours"),
                                             requete.lastError().text());
            }
            ++ecrits;
        }
        validationLancee = true;
        base.validerTransaction();
    } catch (...) {
        if (!validationLancee) {
            base.annulerTransactionSecurise();
        }
        throw;
    }
    return ecrits;
}
