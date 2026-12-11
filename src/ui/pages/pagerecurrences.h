#ifndef PAGERECURRENCES_H
#define PAGERECURRENCES_H

#include "ui/pagebase.h"

#include <exception>

class CarteIndicateur;
class CategorieService;
class CompteService;
class QLabel;
class QPushButton;
class QTableWidget;
class RecurrenceService;

/**
 * @brief Page « Récurrences » : loyers, salaires, abonnements, tontines...
 *
 * Trois cartes resument l'effet des recurrences actives sur un mois
 * (entrees, sorties, reste). La table liste chaque recurrence avec sa
 * prochaine echeance ; on peut en ajouter, les modifier, les suspendre ou
 * les supprimer. Les echeances arrivees a terme sont creees par
 * RecurrenceService::genererEcheances().
 */
class PageRecurrences final : public PageBase
{
    Q_OBJECT

public:
    PageRecurrences(RecurrenceService *recurrences, CompteService *comptes,
                    CategorieService *categories, QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

private slots:
    void ajouter();
    void modifier();
    void basculer();
    void supprimer();
    void mettreAJourBoutons();

private:
    int idSelectionne() const;
    /** @brief Cree les echeances dues et previent l'utilisateur de ce qui a ete fait. */
    void genererEtInformer();
    void afficherErreur(const QString &titre, const std::exception &exception);

    RecurrenceService *m_recurrences;
    CompteService *m_comptes;
    CategorieService *m_categories;
    CarteIndicateur *m_carteEntrees;
    CarteIndicateur *m_carteSorties;
    CarteIndicateur *m_carteReste;
    QTableWidget *m_table;
    QLabel *m_vide;
    QPushButton *m_boutonAjouter;
    QPushButton *m_boutonModifier;
    QPushButton *m_boutonSuspendre;
    QPushButton *m_boutonSupprimer;
};

#endif // PAGERECURRENCES_H
