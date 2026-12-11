#include "export/rapportmensuel.h"

#include <QLocale>

#include <algorithm>

RapportMensuel::LigneCategorie::LigneCategorie(const QString &nom, const QColor &couleur,
                                               qint64 montant)
    : m_nom(nom), m_couleur(couleur), m_montant(montant)
{
}

RapportMensuel::LigneBudget::LigneBudget(const QString &nom, qint64 plafond, qint64 depense,
                                         double taux, EtatBudget etat)
    : m_nom(nom), m_plafond(plafond), m_depense(depense), m_taux(taux), m_etat(etat)
{
}

RapportMensuel::LigneCompte::LigneCompte(const QString &nom, qint64 solde)
    : m_nom(nom), m_solde(solde)
{
}

RapportMensuel::RapportMensuel(const QDate &mois)
    : m_debut(QDate(mois.year(), mois.month(), 1))
{
}

QDate RapportMensuel::fin() const
{
    return m_debut.addMonths(1).addDays(-1);
}

QString RapportMensuel::titre() const
{
    QString texte = QLocale(QLocale::French).toString(m_debut, QStringLiteral("MMMM yyyy"));
    if (!texte.isEmpty()) {
        texte[0] = texte.at(0).toUpper();
    }
    return texte;
}

QString RapportMensuel::nomMoisPrecedent() const
{
    return QLocale(QLocale::French).monthName(m_debut.addMonths(-1).month());
}

void RapportMensuel::definirTotaux(qint64 revenus, qint64 depenses)
{
    m_revenus = revenus;
    m_depenses = depenses;
}

void RapportMensuel::definirMoisPrecedent(qint64 revenus, qint64 depenses)
{
    m_revenusAvant = revenus;
    m_depensesAvant = depenses;
}

void RapportMensuel::ajouterCategorie(const LigneCategorie &ligne)
{
    m_categories.append(ligne);
}

void RapportMensuel::ajouterBudget(const LigneBudget &ligne)
{
    m_budgets.append(ligne);
}

void RapportMensuel::ajouterCompte(const LigneCompte &ligne)
{
    m_comptes.append(ligne);
}

void RapportMensuel::ajouterTransaction(const LigneExport &ligne)
{
    m_transactions.append(ligne);
}

void RapportMensuel::ordonner()
{
    std::stable_sort(m_categories.begin(), m_categories.end(),
                     [](const LigneCategorie &a, const LigneCategorie &b) {
                         return a.montant() > b.montant();
                     });
    std::stable_sort(m_transactions.begin(), m_transactions.end(),
                     [](const LigneExport &a, const LigneExport &b) { return a.date < b.date; });
}

double RapportMensuel::tauxEpargne() const
{
    if (m_revenus <= 0 || solde() <= 0) {
        return 0.0;
    }
    return static_cast<double>(solde()) / static_cast<double>(m_revenus);
}
