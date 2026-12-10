#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

#include <memory>

class BudgetRepository;
class BudgetService;
class CategorieRepository;
class CategorieService;
class CompteRepository;
class CompteService;
class PageBase;
class QLabel;
class QListWidget;
class QStackedWidget;
class TransactionRepository;
class TransactionService;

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
    /** @brief Rafraichit toutes les pages (apres une reinitialisation). */
    void rafraichirTout();

private:
    void ajouterPage(PageBase *page);
    /** @brief Construit la barre laterale (logo, navigation, mention Qt). */
    QWidget *construireBarreLaterale();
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

    QListWidget *m_navigation;
    QLabel *m_titrePage;
    QStackedWidget *m_pile;
    QVector<PageBase *> m_pages;
};

#endif // MAINWINDOW_H
