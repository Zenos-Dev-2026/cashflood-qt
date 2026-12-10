#include "ui/mainwindow.h"

#include "data/budgetrepository.h"
#include "data/categorierepository.h"
#include "data/compterepository.h"
#include "data/transactionrepository.h"
#include "services/budgetservice.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"
#include "ui/pagebase.h"
#include "ui/pages/pagebudgets.h"
#include "ui/pages/pagecategories.h"
#include "ui/pages/pagecomptes.h"
#include "ui/pages/pageparametres.h"
#include "ui/pages/pagetransactions.h"

#ifdef CASHFLOOD_QT_CHARTS
#include "ui/pages/pagetableaudebord.h"
#endif

#include <QHBoxLayout>
#include <QListWidget>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_depotComptes(std::make_unique<CompteRepository>())
    , m_depotTransactions(std::make_unique<TransactionRepository>())
    , m_depotCategories(std::make_unique<CategorieRepository>())
    , m_depotBudgets(std::make_unique<BudgetRepository>())
    , m_serviceComptes(std::make_unique<CompteService>(m_depotComptes.get()))
    , m_serviceTransactions(std::make_unique<TransactionService>(m_depotTransactions.get(),
                                                                 m_depotComptes.get()))
    , m_serviceCategories(new CategorieService(m_depotCategories.get(),
                                               m_depotTransactions.get(), this))
    , m_serviceBudgets(new BudgetService(m_depotBudgets.get(),
                                         m_depotTransactions.get(), this))
    , m_navigation(new QListWidget(this))
    , m_pile(new QStackedWidget(this))
{
    setWindowTitle(tr("Ca$hfl00d"));
    resize(1150, 720);

    m_navigation->setFixedWidth(190);
    m_navigation->setSpacing(2);

    auto *centre = new QWidget(this);
    auto *disposition = new QHBoxLayout(centre);
    disposition->addWidget(m_navigation);
    disposition->addWidget(m_pile, 1);
    setCentralWidget(centre);

#ifdef CASHFLOOD_QT_CHARTS
    ajouterPage(new PageTableauDeBord(m_serviceBudgets, m_serviceCategories, this));
#endif
    ajouterPage(new PageComptes(m_serviceComptes.get(), m_serviceTransactions.get(), this));
    ajouterPage(new PageTransactions(m_serviceComptes.get(), m_serviceTransactions.get(),
                                     m_serviceCategories, this));
    ajouterPage(new PageCategories(m_serviceCategories, this));
    ajouterPage(new PageBudgets(m_serviceBudgets, m_serviceCategories, this));

    auto *parametres = new PageParametres(this);
    connect(parametres, &PageParametres::donneesReinitialisees,
            this, &MainWindow::rafraichirTout);
    ajouterPage(parametres);

    connect(m_navigation, &QListWidget::currentRowChanged,
            this, &MainWindow::afficherPage);
    m_navigation->setCurrentRow(0);
}

// Defini ici, ou les types des repositories et services sont complets
// (necessaire pour detruire les std::unique_ptr).
MainWindow::~MainWindow() = default;

void MainWindow::ajouterPage(PageBase *page)
{
    m_pages.append(page);
    m_pile->addWidget(page);
    m_navigation->addItem(page->titre());
}

void MainWindow::afficherPage(int index)
{
    if (index < 0 || index >= m_pages.size()) {
        return;
    }
    m_pile->setCurrentIndex(index);
    m_pages.at(index)->rafraichir();   // polymorphisme : chaque page sait se recharger
}

void MainWindow::rafraichirTout()
{
    for (PageBase *page : m_pages) {
        page->rafraichir();
    }
}
