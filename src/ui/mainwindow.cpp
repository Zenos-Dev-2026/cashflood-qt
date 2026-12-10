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

#include "ui/theme/thememanager.h"

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QStackedWidget>
#include <QVBoxLayout>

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
    , m_titrePage(new QLabel(this))
    , m_pile(new QStackedWidget(this))
{
    setWindowTitle(tr("Ca$hfl00d"));
    resize(1200, 760);
    setMinimumSize(980, 620);

    // Zone de contenu : titre de la page courante au-dessus de la pile de pages.
    auto *zoneContenu = new QWidget(this);
    zoneContenu->setObjectName(QStringLiteral("zoneContenu"));
    zoneContenu->setAttribute(Qt::WA_StyledBackground, true);
    m_titrePage->setObjectName(QStringLiteral("titrePage"));
    auto *dispositionContenu = new QVBoxLayout(zoneContenu);
    dispositionContenu->setContentsMargins(28, 20, 28, 20);
    dispositionContenu->setSpacing(8);
    dispositionContenu->addWidget(m_titrePage);
    dispositionContenu->addWidget(m_pile, 1);

    auto *centre = new QWidget(this);
    auto *disposition = new QHBoxLayout(centre);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(construireBarreLaterale());
    disposition->addWidget(zoneContenu, 1);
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

QWidget *MainWindow::construireBarreLaterale()
{
    auto *barre = new QWidget(this);
    barre->setObjectName(QStringLiteral("barreLaterale"));
    barre->setAttribute(Qt::WA_StyledBackground, true);
    barre->setFixedWidth(230);

    // Logo : le « $ » et les « 00 » reprennent le vert Neon de Qt.
    auto *logo = new QLabel(barre);
    logo->setObjectName(QStringLiteral("logo"));
    logo->setTextFormat(Qt::RichText);
    logo->setText(QStringLiteral("Ca<span style=\"color:%1\">$</span>hfl"
                                 "<span style=\"color:%1\">00</span>d")
                      .arg(ThemeManager::NEON));

    auto *sousTitre = new QLabel(tr("Finances personnelles"), barre);
    sousTitre->setObjectName(QStringLiteral("sousTitre"));

    m_navigation->setObjectName(QStringLiteral("navigation"));
    m_navigation->setParent(barre);
    m_navigation->setCursor(Qt::PointingHandCursor);

    auto *mentionQt = new QLabel(tr("Construit avec Qt %1").arg(QString::fromLatin1(qVersion())), barre);
    mentionQt->setObjectName(QStringLiteral("mentionQt"));

    auto *disposition = new QVBoxLayout(barre);
    disposition->setContentsMargins(14, 22, 14, 14);
    disposition->setSpacing(0);
    disposition->addWidget(logo);
    disposition->addWidget(sousTitre);
    disposition->addWidget(m_navigation, 1);
    disposition->addWidget(mentionQt);
    return barre;
}

void MainWindow::animerApparition(QWidget *page)
{
    auto *effet = new QGraphicsOpacityEffect(page);
    page->setGraphicsEffect(effet);   // la page devient proprietaire de l'effet

    auto *animation = new QPropertyAnimation(effet, "opacity", page);
    animation->setDuration(220);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    // Une fois visible, on retire l'effet : le rendu redevient direct (graphiques compris).
    connect(animation, &QPropertyAnimation::finished, page, [page] {
        page->setGraphicsEffect(nullptr);
    });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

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
    PageBase *page = m_pages.at(index);
    m_pile->setCurrentIndex(index);
    m_titrePage->setText(page->titre());
    page->rafraichir();   // polymorphisme : chaque page sait se recharger
    animerApparition(page);
}

void MainWindow::rafraichirTout()
{
    for (PageBase *page : m_pages) {
        page->rafraichir();
    }
}
