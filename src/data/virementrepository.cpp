#include "data/virementrepository.h"

#include <QObject>

QVector<std::shared_ptr<Virement>> VirementRepository::trouverTous() const
{
    assurerTable();
    return SqlRepository<Virement>::trouverTous();
}

std::shared_ptr<Virement> VirementRepository::trouverParId(int id) const
{
    assurerTable();
    return SqlRepository<Virement>::trouverParId(id);
}

void VirementRepository::sauvegarder(Virement &entite)
{
    assurerTable();
    SqlRepository<Virement>::sauvegarder(entite);
}

void VirementRepository::supprimer(int id)
{
    assurerTable();
    SqlRepository<Virement>::supprimer(id);
}

void VirementRepository::assurerTable() const
{
    QSqlQuery requete;
    const QString table = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS virements ("
        "id                  INTEGER PRIMARY KEY AUTOINCREMENT,"
        "compte_source       INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
        "compte_destination  INTEGER NOT NULL REFERENCES comptes(id) ON DELETE CASCADE,"
        "montant             INTEGER NOT NULL CHECK (montant > 0),"
        "date                TEXT    NOT NULL,"
        "libelle             TEXT,"
        "CHECK (compte_source <> compte_destination)"
        ");");
    if (!requete.exec(table)) {
        throw BaseDeDonneesException(QObject::tr("création de la table virements"),
                                     requete.lastError().text());
    }
}

QString VirementRepository::nomTable() const
{
    return QStringLiteral("virements");
}

QString VirementRepository::nomEntite() const
{
    return QObject::tr("Virement");
}

QStringList VirementRepository::colonnes() const
{
    return {QStringLiteral("compte_source"), QStringLiteral("compte_destination"),
            QStringLiteral("montant"), QStringLiteral("date"), QStringLiteral("libelle")};
}

void VirementRepository::lierValeurs(QSqlQuery &requete, const Virement &entite) const
{
    requete.addBindValue(entite.compteSource());
    requete.addBindValue(entite.compteDestination());
    requete.addBindValue(entite.montant());
    requete.addBindValue(entite.date().toString(Qt::ISODate));
    requete.addBindValue(entite.libelle());
}

std::shared_ptr<Virement> VirementRepository::versEntite(const QSqlRecord &ligne) const
{
    const int id = ligne.value(QStringLiteral("id")).toInt();
    const QDate date = QDate::fromString(ligne.value(QStringLiteral("date")).toString(), Qt::ISODate);
    if (!date.isValid()) {
        throw BaseDeDonneesException(QObject::tr("lecture d'un virement"),
                                     QObject::tr("date invalide pour le virement %1").arg(id));
    }
    return std::make_shared<Virement>(id, ligne.value(QStringLiteral("compte_source")).toInt(),
                                      ligne.value(QStringLiteral("compte_destination")).toInt(),
                                      ligne.value(QStringLiteral("montant")).toLongLong(), date,
                                      ligne.value(QStringLiteral("libelle")).toString());
}
