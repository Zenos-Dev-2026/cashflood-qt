#ifndef TAUXCHANGEREPOSITORY_H
#define TAUXCHANGEREPOSITORY_H

#include "models/devise.h"

#include <QDate>
#include <QString>
#include <QVector>

/**
 * @brief Acces aux tables « devises » et « taux_change » creees par DatabaseManager.
 *
 * Un taux est enregistre sous la forme « 1 <devise> = taux XOF » (devise_cible = XOF),
 * comme le taux EUR/XOF insere a la creation de la base. La cle de taux_change etant
 * composee (source, cible, date), cette classe n'implemente pas IRepository<T>.
 */
class TauxChangeRepository
{
public:
    /** @brief Un taux enregistre. */
    class Taux
    {
    public:
        Taux(const QString &code = QString(), double valeur = 0.0, const QDate &date = QDate(),
             const QString &source = QString());
        QString code() const { return m_code; }
        double valeur() const { return m_valeur; }
        QDate date() const { return m_date; }
        QString source() const { return m_source; }

    private:
        QString m_code;
        double m_valeur;
        QDate m_date;
        QString m_source;
    };

    /** @brief Dernier taux connu de chaque devise vers le franc CFA. */
    QVector<Taux> derniersTaux() const;

    /**
     * @brief Enregistre « 1 devise = valeur XOF » a la date donnee (remplace un taux du meme jour).
     * La devise est ajoutee a la table « devises » si elle n'y est pas.
     * @throws BaseDeDonneesException en cas d'echec.
     */
    void enregistrer(const Devise &devise, double valeur, const QDate &date);
};

#endif // TAUXCHANGEREPOSITORY_H
