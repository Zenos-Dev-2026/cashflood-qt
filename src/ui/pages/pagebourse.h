#ifndef PAGEBOURSE_H
#define PAGEBOURSE_H

#include "bourse/pointcours.h"
#include "ui/pagebase.h"

class BourseService;
class GraphiqueProjection;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class RecurrenceService;
class TelechargeurCours;

/**
 * @brief Page « Bourse » : titres suivis, analyse de l'historique, projection en
 * fourchettes (Monte Carlo) validee sur le passe, et plan d'investissement long terme.
 *
 * Tout est presente comme une simulation pedagogique : aucune promesse de cours.
 */
class PageBourse final : public PageBase
{
    Q_OBJECT

public:
    PageBourse(BourseService *bourse, RecurrenceService *recurrences, QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

private slots:
    void ajouterTitre();
    void supprimerTitre();
    void importerCsv();
    void telecharger();
    void afficherAnalyse();
    void calculerPlan();

private:
    QWidget *construireOngletAnalyse();
    QWidget *construireOngletPlan();
    int titreSelectionne() const;
    QString deviseSelectionnee() const;
    /** @brief Enregistre une serie pour le titre choisi et informe l'utilisateur. */
    void enregistrerSerie(int instrumentId, const SerieCours &serie, const QString &origine);
    /** @brief Pre-remplit la capacite mensuelle a partir des operations recurrentes. */
    void proposerCapacite();

    BourseService *m_bourse;
    RecurrenceService *m_recurrences;
    TelechargeurCours *m_telechargeur;
    /** @brief Titre dont l'historique est en cours de telechargement. */
    int m_idTelechargement = 0;
    QListWidget *m_titres;
    QPushButton *m_boutonTelecharger;
    QPushButton *m_boutonImporter;
    QPushButton *m_boutonSupprimer;
    QLabel *m_etat;
    // Onglet Analyse
    QLabel *m_valeurs[6];
    QComboBox *m_horizon;
    GraphiqueProjection *m_graphique;
    QLabel *m_fiabilite;
    // Onglet Plan
    QSpinBox *m_horizonPlan;
    QComboBox *m_reaction;
    QComboBox *m_fondsUrgence;
    QSpinBox *m_capacite;
    QDoubleSpinBox *m_tauxSur;
    QLabel *m_resultatPlan;
};

#endif // PAGEBOURSE_H
