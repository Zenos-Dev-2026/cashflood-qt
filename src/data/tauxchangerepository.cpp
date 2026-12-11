#include "data/tauxchangerepository.h"

#include "core/basededonneesexception.h"
#include "data/databasemanager.h"

#include <QObject>
#include <QVariant>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>

TauxChangeRepository::Taux::Taux(const QString &code, double valeur, const QDate &date,
                                 const QString &source)
    : m_code(code), m_valeur(valeur), m_date(date), m_source(source)
{
}

QVector<TauxChangeRepository::Taux> TauxChangeRepository::derniersTaux() const
{
    QVector<Taux> liste;
    QSqlQuery requete;
    // Pour chaque devise, la ligne la plus recente vers XOF.
    const QString instruction = QStringLiteral(
        "SELECT t.devise_source, t.taux, t.date, t.source FROM taux_change t "
        "WHERE t.devise_cible = :cible AND t.date = (SELECT MAX(u.date) FROM taux_change u "
        "WHERE u.devise_source = t.devise_source AND u.devise_cible = t.devise_cible) "
        "ORDER BY t.devise_source");
    if (!requete.prepare(instruction)) {
        throw BaseDeDonneesException(QObject::tr("lecture des taux de change"),
                                     requete.lastError().text());
    }
    requete.bindValue(QStringLiteral(":cible"), Devise::reference());
    if (!requete.exec()) {
        throw BaseDeDonneesException(QObject::tr("lecture des taux de change"),
                                     requete.lastError().text());
    }
    while (requete.next()) {
        liste.append(Taux(requete.value(0).toString(), requete.value(1).toDouble(),
                          QDate::fromString(requete.value(2).toString(), Qt::ISODate),
                          requete.value(3).toString()));
    }
    return liste;
}

void TauxChangeRepository::enregistrer(const Devise &devise, double valeur, const QDate &date)
{
    DatabaseManager &base = DatabaseManager::instance();
    bool validationLancee = false;
    try {
        base.commencerTransaction();
        {
            QSqlQuery ajoutDevise;
            ajoutDevise.prepare(QStringLiteral(
                "INSERT OR IGNORE INTO devises (code, nom, symbole, decimales) "
                "VALUES (?, ?, ?, ?)"));
            ajoutDevise.addBindValue(devise.code());
            ajoutDevise.addBindValue(devise.nom().isEmpty() ? devise.code() : devise.nom());
            ajoutDevise.addBindValue(devise.symbole());
            ajoutDevise.addBindValue(devise.decimales());
            if (!ajoutDevise.exec()) {
                throw BaseDeDonneesException(QObject::tr("ajout de la devise %1").arg(devise.code()),
                                             ajoutDevise.lastError().text());
            }
        }
        {
            QSqlQuery ajoutTaux;
            ajoutTaux.prepare(QStringLiteral(
                "INSERT OR REPLACE INTO taux_change (devise_source, devise_cible, taux, date, source) "
                "VALUES (?, ?, ?, ?, 'manuel')"));
            ajoutTaux.addBindValue(devise.code());
            ajoutTaux.addBindValue(Devise::reference());
            ajoutTaux.addBindValue(valeur);
            ajoutTaux.addBindValue(date.toString(Qt::ISODate));
            if (!ajoutTaux.exec()) {
                throw BaseDeDonneesException(QObject::tr("enregistrement du taux %1").arg(devise.code()),
                                             ajoutTaux.lastError().text());
            }
        }
        validationLancee = true;
        base.validerTransaction();
    } catch (...) {
        if (!validationLancee) {
            base.annulerTransactionSecurise();
        }
        throw;
    }
}
