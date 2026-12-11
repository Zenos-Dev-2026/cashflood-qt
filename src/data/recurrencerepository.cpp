#include "data/recurrencerepository.h"

#include "models/transactionfactory.h"

#include <QObject>

QVector<std::shared_ptr<Recurrence>> RecurrenceRepository::trouverTous() const
{
    assurerTable();
    return SqlRepository<Recurrence>::trouverTous();
}

std::shared_ptr<Recurrence> RecurrenceRepository::trouverParId(int id) const
{
    assurerTable();
    return SqlRepository<Recurrence>::trouverParId(id);
}

void RecurrenceRepository::sauvegarder(Recurrence &entite)
{
    assurerTable();
    SqlRepository<Recurrence>::sauvegarder(entite);
}

void RecurrenceRepository::supprimer(int id)
{
    assurerTable();
    SqlRepository<Recurrence>::supprimer(id);
}

void RecurrenceRepository::assurerTable() const
{
    QSqlQuery requete;
    const QString table = QStringLiteral(
        "CREATE TABLE IF NOT EXISTS recurrences ("
        "id              INTEGER PRIMARY KEY AUTOINCREMENT,"
        "compte_id       INTEGER NOT NULL REFERENCES comptes(id)    ON DELETE CASCADE,"
        "categorie_id    INTEGER NOT NULL REFERENCES categories(id) ON DELETE CASCADE,"
        "type            INTEGER NOT NULL CHECK (type IN (0, 1)),"
        "montant         INTEGER NOT NULL CHECK (montant > 0),"
        "libelle         TEXT    NOT NULL,"
        "frequence       INTEGER NOT NULL CHECK (frequence BETWEEN 0 AND 3),"
        "date_debut      TEXT    NOT NULL,"
        "date_fin        TEXT,"
        "nombre_generees INTEGER NOT NULL DEFAULT 0 CHECK (nombre_generees >= 0),"
        "active          INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1))"
        ");");
    if (!requete.exec(table)) {
        throw BaseDeDonneesException(QObject::tr("création de la table recurrences"),
                                     requete.lastError().text());
    }
    if (!requete.exec(QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_rec_compte ON recurrences(compte_id);"))) {
        throw BaseDeDonneesException(QObject::tr("création de l'index des recurrences"),
                                     requete.lastError().text());
    }
}

QString RecurrenceRepository::nomTable() const
{
    return QStringLiteral("recurrences");
}

QString RecurrenceRepository::nomEntite() const
{
    return QObject::tr("Opération récurrente");
}

QStringList RecurrenceRepository::colonnes() const
{
    return {QStringLiteral("compte_id"), QStringLiteral("categorie_id"), QStringLiteral("type"),
            QStringLiteral("montant"), QStringLiteral("libelle"), QStringLiteral("frequence"),
            QStringLiteral("date_debut"), QStringLiteral("date_fin"),
            QStringLiteral("nombre_generees"), QStringLiteral("active")};
}

void RecurrenceRepository::lierValeurs(QSqlQuery &requete, const Recurrence &entite) const
{
    requete.addBindValue(entite.compteId());
    requete.addBindValue(entite.categorieId());
    requete.addBindValue(TransactionFactory::typeVersInt(entite.type()));
    requete.addBindValue(entite.montant());
    requete.addBindValue(entite.libelle());
    requete.addBindValue(static_cast<int>(entite.frequence()));
    requete.addBindValue(entite.dateDebut().toString(Qt::ISODate));
    // Pas de date de fin : NULL en base.
    requete.addBindValue(entite.dateFin().isValid()
                             ? QVariant(entite.dateFin().toString(Qt::ISODate))
                             : QVariant(QVariant::String));
    requete.addBindValue(entite.nombreGenerees());
    requete.addBindValue(entite.estActive() ? 1 : 0);
}

std::shared_ptr<Recurrence> RecurrenceRepository::versEntite(const QSqlRecord &ligne) const
{
    const int id = ligne.value(QStringLiteral("id")).toInt();
    const int typeBrut = ligne.value(QStringLiteral("type")).toInt();
    const int frequenceBrute = ligne.value(QStringLiteral("frequence")).toInt();
    const QDate debut = QDate::fromString(ligne.value(QStringLiteral("date_debut")).toString(),
                                          Qt::ISODate);
    if ((typeBrut != 0 && typeBrut != 1) || frequenceBrute < 0 || frequenceBrute > 3
        || !debut.isValid()) {
        throw BaseDeDonneesException(QObject::tr("lecture d'une opération récurrente"),
                                     QObject::tr("valeurs incohérentes pour la récurrence %1")
                                         .arg(id));
    }
    const QVariant fin = ligne.value(QStringLiteral("date_fin"));
    return std::make_shared<Recurrence>(
        id, ligne.value(QStringLiteral("compte_id")).toInt(),
        ligne.value(QStringLiteral("categorie_id")).toInt(),
        TransactionFactory::typeDepuisInt(typeBrut),
        ligne.value(QStringLiteral("montant")).toLongLong(),
        ligne.value(QStringLiteral("libelle")).toString(),
        Recurrence::frequenceDepuisInt(frequenceBrute), debut,
        fin.isNull() ? QDate() : QDate::fromString(fin.toString(), Qt::ISODate),
        ligne.value(QStringLiteral("nombre_generees")).toInt(),
        ligne.value(QStringLiteral("active")).toInt() != 0);
}
