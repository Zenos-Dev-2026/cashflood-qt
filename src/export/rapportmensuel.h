#ifndef RAPPORTMENSUEL_H
#define RAPPORTMENSUEL_H

#include "export/ligneexport.h"
#include "models/budget.h"

#include <QColor>
#include <QDate>
#include <QString>
#include <QVector>

/**
 * @brief Bilan d'un mois, pret a etre mis en page (PDF).
 *
 * Objet valeur : il ne connait ni la base ni les services. Il est rempli par
 * ConstructeurRapport puis lu par RapportPdf, ce qui separe le calcul des
 * chiffres de leur presentation.
 */
class RapportMensuel
{
public:
    /** @brief Total des depenses d'une categorie sur le mois. */
    class LigneCategorie
    {
    public:
        LigneCategorie(const QString &nom = QString(), const QColor &couleur = QColor(),
                       qint64 montant = 0);
        QString nom() const { return m_nom; }
        QColor couleur() const { return m_couleur; }
        qint64 montant() const { return m_montant; }

    private:
        QString m_nom;
        QColor m_couleur;
        qint64 m_montant;
    };

    /** @brief Consommation d'un budget a la fin du mois (ou aujourd'hui pour le mois en cours). */
    class LigneBudget
    {
    public:
        LigneBudget(const QString &nom = QString(), qint64 plafond = 0, qint64 depense = 0,
                    double taux = 0.0, EtatBudget etat = EtatBudget::Ok);
        QString nom() const { return m_nom; }
        qint64 plafond() const { return m_plafond; }
        qint64 depense() const { return m_depense; }
        double taux() const { return m_taux; }
        EtatBudget etat() const { return m_etat; }

    private:
        QString m_nom;
        qint64 m_plafond;
        qint64 m_depense;
        double m_taux;
        EtatBudget m_etat;
    };

    /** @brief Solde actuel d'un compte. */
    class LigneCompte
    {
    public:
        LigneCompte(const QString &nom = QString(), qint64 solde = 0);
        QString nom() const { return m_nom; }
        qint64 solde() const { return m_solde; }

    private:
        QString m_nom;
        qint64 m_solde;
    };

    /** @param mois n'importe quel jour du mois voulu. */
    explicit RapportMensuel(const QDate &mois = QDate::currentDate());

    /** @brief Premier jour du mois. */
    QDate debut() const { return m_debut; }
    /** @brief Dernier jour du mois. */
    QDate fin() const;
    /** @brief Mois en toutes lettres avec majuscule : « Décembre 2026 ». */
    QString titre() const;
    /** @brief Nom du mois precedent : « novembre ». */
    QString nomMoisPrecedent() const;

    void definirTotaux(qint64 revenus, qint64 depenses);
    void definirMoisPrecedent(qint64 revenus, qint64 depenses);
    void ajouterCategorie(const LigneCategorie &ligne);
    void ajouterBudget(const LigneBudget &ligne);
    void ajouterCompte(const LigneCompte &ligne);
    void ajouterTransaction(const LigneExport &ligne);
    /** @brief Trie les categories par montant decroissant et les transactions par date. */
    void ordonner();

    qint64 revenus() const { return m_revenus; }
    qint64 depenses() const { return m_depenses; }
    qint64 solde() const { return m_revenus - m_depenses; }
    qint64 revenusMoisPrecedent() const { return m_revenusAvant; }
    qint64 depensesMoisPrecedent() const { return m_depensesAvant; }
    /** @brief Part des revenus non depensee, entre 0 et 1 (0 sans revenu ou si deficit). */
    double tauxEpargne() const;
    /** @brief Vrai si aucune operation n'a ete enregistree sur le mois. */
    bool estVide() const { return m_transactions.isEmpty(); }

    const QVector<LigneCategorie> &categories() const { return m_categories; }
    const QVector<LigneBudget> &budgets() const { return m_budgets; }
    const QVector<LigneCompte> &comptes() const { return m_comptes; }
    const QVector<LigneExport> &transactions() const { return m_transactions; }

private:
    QDate m_debut;
    qint64 m_revenus = 0;
    qint64 m_depenses = 0;
    qint64 m_revenusAvant = 0;
    qint64 m_depensesAvant = 0;
    QVector<LigneCategorie> m_categories;
    QVector<LigneBudget> m_budgets;
    QVector<LigneCompte> m_comptes;
    QVector<LigneExport> m_transactions;
};

#endif // RAPPORTMENSUEL_H
