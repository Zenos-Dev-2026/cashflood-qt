#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QHash>
#include <QMainWindow>
#include <QVector>

#include "ui/theme/iconesnavigation.h"
#include "ui/widgets/visiteguidee.h"
#include "models/budget.h"

#include <memory>

class BudgetRepository;
class ConstructeurRapport;
class ConvertisseurDevises;
class TauxChangeRepository;
class BudgetService;
class CategorieRepository;
class CategorieService;
class CompteRepository;
class CompteService;
class BourseService;
class CoursRepository;
class InstrumentRepository;
class ObjectifRepository;
class ObjectifService;
class PageBase;
class QLabel;
class QListWidget;
class QStackedWidget;
class QSystemTrayIcon;
class RecurrenceRepository;
class RecurrenceService;
class SauvegardeService;
class TransactionRepository;
class TransactionService;
class VirementRepository;
class VirementService;

/**
 * @brief Fenetre principale de Ca$hfl00d.
 *
 * C'est le point d'assemblage de l'application : elle cree les repositories
 * SQL (couche data), les injecte dans les services (couche services), puis
 * cree les pages. Elle ne connait les pages qu'a travers PageBase et les
 * rafraichit de facon polymorphe a chaque changement de page.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    /** @brief Affiche la page choisie dans la navigation et la rafraichit. */
    void afficherPage(int index);
    /** @brief Rafraichit toutes les pages (apres une reinitialisation ou une restauration). */
    void rafraichirTout();
    /** @brief Lance la visite guidee (premier demarrage, bouton d'aide ou Parametres). */
    void lancerVisite();
    /**
     * @brief Compare l'etat de chaque budget a l'etat precedent et previent
     * l'utilisateur (notification Windows) quand un budget passe en alerte ou en depassement.
     */
    void verifierBudgets();
    /** @brief Cree les transactions des operations recurrentes arrivees a echeance. */
    void genererEcheances();
    /** @brief Rafraichit les pages et previent l'utilisateur apres une creation automatique. */
    void signalerEcheances(int nombre);

private:
    void ajouterPage(PageBase *page, IconesNavigation::Forme icone);
    /** @brief Construit la barre laterale (logo, navigation, mention Qt). */
    QWidget *construireBarreLaterale();
    /** @brief Prepare les etapes de la visite guidee, page par page. */
    void construireVisite(PageBase *tableauDeBord, PageBase *comptes, PageBase *transactions,
                          PageBase *categories, PageBase *budgets, PageBase *recurrences,
                          PageBase *objectifs, PageBase *bourse, PageBase *parametres);
    /** @brief Raccourcis clavier : Ctrl+1..9 (pages), Ctrl+N, Ctrl+F, Ctrl+E, Ctrl+I, Ctrl+P, Ctrl+S, F1. */
    void installerRaccourcis(QWidget *pageTransactions, QWidget *pageParametres);
    /** @brief Clique sur le bouton nomme de la page, s'il est visible et actif. */
    static void cliquer(QWidget *page, const QString &nomBouton);
    /** @brief Position d'un widget dans la fenetre (rectangle vide s'il est cache). */
    QRect zoneDe(const QWidget *widget) const;
    /** @brief Fait apparaitre la page en fondu (QPropertyAnimation sur l'opacite). */
    void animerApparition(QWidget *page);

    // Couche data : une instance par table, detenue par la fenetre.
    std::unique_ptr<CompteRepository> m_depotComptes;
    std::unique_ptr<TransactionRepository> m_depotTransactions;
    std::unique_ptr<CategorieRepository> m_depotCategories;
    std::unique_ptr<BudgetRepository> m_depotBudgets;

    // Couche services (B : objets simples ; C : QObject enfants de la fenetre).
    std::unique_ptr<CompteService> m_serviceComptes;
    std::unique_ptr<TransactionService> m_serviceTransactions;
    CategorieService *m_serviceCategories;
    BudgetService *m_serviceBudgets;
    std::unique_ptr<VirementRepository> m_depotVirements;
    VirementService *m_serviceVirements = nullptr;
    std::unique_ptr<InstrumentRepository> m_depotInstruments;
    std::unique_ptr<CoursRepository> m_depotCours;
    BourseService *m_serviceBourse = nullptr;
    std::unique_ptr<ObjectifRepository> m_depotObjectifs;
    ObjectifService *m_serviceObjectifs = nullptr;
    std::unique_ptr<RecurrenceRepository> m_depotRecurrences;
    RecurrenceService *m_serviceRecurrences = nullptr;
    std::unique_ptr<ConstructeurRapport> m_constructeurRapport;
    std::unique_ptr<SauvegardeService> m_sauvegardes;
    std::unique_ptr<TauxChangeRepository> m_depotTaux;
    std::unique_ptr<ConvertisseurDevises> m_convertisseur;

    QListWidget *m_navigation;
    QLabel *m_titrePage;
    QLabel *m_datePage;
    QStackedWidget *m_pile;
    QVector<PageBase *> m_pages;
    QVector<EtapeVisite> m_etapesVisite;
    bool m_visiteEnCours = false;
    QSystemTrayIcon *m_notifications;
    QHash<int, EtatBudget> m_etatsBudgets;   // dernier etat connu de chaque budget
};

#endif // MAINWINDOW_H
