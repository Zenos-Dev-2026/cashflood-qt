#include "data/objectifrepository.h"

#include <QObject>

QVector<std::shared_ptr<ObjectifEpargne>> ObjectifRepository::trouverTous() const
{
    assurerTable();
    return SqlRepository<ObjectifEpargne>::trouverTous();
}

std::shared_ptr<ObjectifEpargne> ObjectifRepository::trouverParId(int id) const
{
    assurerTable();
    return SqlRepository<ObjectifEpargne>::trouverParId(id);
}

void ObjectifRepository::sauvegarder(ObjectifEpargne &entite)
{
    assurerTable();
    SqlRepository<ObjectifEpargne>::sauvegarder(entite);
}

void ObjectifRepository::supprimer(int id)
{
    assurerTable();
    SqlRepository<ObjectifEpargne>::supprimer(id);
}

void ObjectifRepository::assurerTable() const
{
    QSqlQuery requete;
    const QString table = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS objectifs ("
        "id             INTEGER PRIMARY KEY AUTOINCREMENT,"
        "nom            TEXT    NOT NULL,"
        "montant_cible  INTEGER NOT NULL CHECK (montant_cible > 0),"
        "compte_id      INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
        "date_limite    TEXT"
        ");");
    if (!requete.exec(table)) {
        throw BaseDeDonneesException(QObject::tr("création de la table objectifs"),
                                     requete.lastError().text());
    }
}

QString ObjectifRepository::nomTable() const
{
    return QStringLiteral("objectifs");
}

QString ObjectifRepository::nomEntite() const
{
    return QObject::tr("Objectif d'épargne");
}

QStringList ObjectifRepository::colonnes() const
{
    return {QStringLiteral("nom"), QStringLiteral("montant_cible"), QStringLiteral("compte_id"),
            QStringLiteral("date_limite")};
}

void ObjectifRepository::lierValeurs(QSqlQuery &requete, const ObjectifEpargne &entite) const
{
    requete.addBindValue(entite.nom());
    requete.addBindValue(entite.montantCible());
    requete.addBindValue(entite.compteId());
    requete.addBindValue(entite.dateLimite().isValid()
                             ? QVariant(entite.dateLimite().toString(Qt::ISODate))
                             : QVariant(QVariant::String));
}

std::shared_ptr<ObjectifEpargne> ObjectifRepository::versEntite(const QSqlRecord &ligne) const
{
    const QVariant limite = ligne.value(QStringLiteral("date_limite"));
    return std::make_shared<ObjectifEpargne>(
        ligne.value(QStringLiteral("id")).toInt(), ligne.value(QStringLiteral("nom")).toString(),
        ligne.value(QStringLiteral("montant_cible")).toLongLong(),
        ligne.value(QStringLiteral("compte_id")).toInt(),
        limite.isNull() ? QDate() : QDate::fromString(limite.toString(), Qt::ISODate));
}
