#include "ui/mainwindow.h"

#include "core/cashfloodexception.h"
#include "data/budgetrepository.h"
#include "data/categorierepository.h"
#include "bourse/bourseservice.h"
#include "bourse/coursrepository.h"
#include "bourse/instrumentrepository.h"
#include "data/compterepository.h"
#include "data/objectifrepository.h"
#include "data/recurrencerepository.h"
#include "data/tauxchangerepository.h"
#include "data/transactionrepository.h"
#include "data/virementrepository.h"
#include "export/constructeurrapport.h"
#include "services/budgetservice.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/convertisseurdevises.h"
#include "services/objectifservice.h"
#include "services/recurrenceservice.h"
#include "services/sauvegardeservice.h"
#include "services/transactionservice.h"
#include "services/virementservice.h"
#include "ui/pagebase.h"
#include "ui/pages/pagebudgets.h"
#include "ui/pages/pagecategories.h"
#include "ui/pages/pagebourse.h"
#include "ui/pages/pagecomptes.h"
#include "ui/pages/pageobjectifs.h"
#include "ui/pages/pageparametres.h"
#include "ui/pages/pagerecurrences.h"
#include "ui/pages/pagetransactions.h"

#ifdef CASHFLOOD_QT_CHARTS
#include "ui/pages/pagetableaudebord.h"
#endif

#include "ui/theme/thememanager.h"

#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QDate>
#include <QStringList>
#include <QLabel>
#include <QLocale>
#include <QLayout>
#include <QListWidget>
#include <QPropertyAnimation>
#include <QKeySequence>
#include <functional>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QSystemTrayIcon>
#include <QSettings>
#include <QTimer>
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
    , m_datePage(new QLabel(this))
    , m_pile(new QStackedWidget(this))
    , m_notifications(new QSystemTrayIcon(this))
{
    setWindowTitle(tr("Ca$hfl00d"));

    // Virements entre comptes : ils entrent dans les soldes, pas dans les revenus/depenses.
    m_depotVirements = std::make_unique<VirementRepository>();
    m_serviceVirements = new VirementService(m_depotVirements.get(), this);
    m_serviceTransactions->definirVirements(m_depotVirements.get());
    m_serviceTransactions->definirCategories(m_depotCategories.get());
    setWindowIcon(IconesNavigation::logo());
    resize(1200, 760);
    setMinimumSize(980, 620);

    // Zone de contenu : titre de la page courante au-dessus de la pile de pages.
    auto *zoneContenu = new QWidget(this);
    zoneContenu->setObjectName(QStringLiteral("zoneContenu"));
    zoneContenu->setAttribute(Qt::WA_StyledBackground, true);
    m_titrePage->setObjectName(QStringLiteral("titrePage"));
    m_datePage->setObjectName(QStringLiteral("datePage"));
    // Date du jour en toutes lettres, avec une majuscule : « Jeudi 10 décembre 2026 ».
    QString aujourdhui = QLocale(QLocale::French).toString(QDate::currentDate(),
                                                           QStringLiteral("dddd d MMMM yyyy"));
    if (!aujourdhui.isEmpty()) {
        aujourdhui[0] = aujourdhui.at(0).toUpper();
    }
    m_datePage->setText(aujourdhui);

    auto *entete = new QHBoxLayout();
    entete->addWidget(m_titrePage);
    entete->addStretch();
    entete->addWidget(m_datePage, 0, Qt::AlignVCenter);

    auto *dispositionContenu = new QVBoxLayout(zoneContenu);
    dispositionContenu->setContentsMargins(32, 24, 32, 24);
    dispositionContenu->setSpacing(12);
    dispositionContenu->addLayout(entete);
    dispositionContenu->addWidget(m_pile, 1);

    auto *centre = new QWidget(this);
    auto *disposition = new QHBoxLayout(centre);
    disposition->setContentsMargins(0, 0, 0, 0);
    disposition->setSpacing(0);
    disposition->addWidget(construireBarreLaterale());
    disposition->addWidget(zoneContenu, 1);
    setCentralWidget(centre);

    PageBase *tableauDeBord = nullptr;
#ifdef CASHFLOOD_QT_CHARTS
    tableauDeBord = new PageTableauDeBord(m_serviceBudgets, m_serviceCategories, this);
    ajouterPage(tableauDeBord, IconesNavigation::Forme::TableauDeBord);
#endif
    auto *comptes = new PageComptes(m_serviceComptes.get(), m_serviceTransactions.get(), this);
    comptes->activerVirements(m_serviceVirements);
    ajouterPage(comptes, IconesNavigation::Forme::Comptes);
    auto *transactions = new PageTransactions(m_serviceComptes.get(), m_serviceTransactions.get(),
                                              m_serviceCategories, this);
    ajouterPage(transactions, IconesNavigation::Forme::Transactions);
    auto *categories = new PageCategories(m_serviceCategories, this);
    ajouterPage(categories, IconesNavigation::Forme::Categories);
    auto *budgets = new PageBudgets(m_serviceBudgets, m_serviceCategories, this);
    ajouterPage(budgets, IconesNavigation::Forme::Budgets);

    // Operations recurrentes : leurs echeances deviennent des transactions.
    m_depotRecurrences = std::make_unique<RecurrenceRepository>();
    m_serviceRecurrences = new RecurrenceService(m_depotRecurrences.get(),
                                                 m_serviceTransactions.get(), this);
    auto *recurrences = new PageRecurrences(m_serviceRecurrences, m_serviceComptes.get(),
                                            m_serviceCategories, this);
    ajouterPage(recurrences, IconesNavigation::Forme::Recurrences);

    // Objectifs d'epargne : la progression suit le solde du compte choisi.
    m_depotObjectifs = std::make_unique<ObjectifRepository>();
    m_serviceObjectifs = new ObjectifService(m_depotObjectifs.get(), m_serviceTransactions.get(),
                                             this);
    auto *objectifs = new PageObjectifs(m_serviceObjectifs, m_serviceComptes.get(), this);
    ajouterPage(objectifs, IconesNavigation::Forme::Objectifs);

    // Bourse : suivi de titres, projections en fourchettes et plan d'investissement.
    m_depotInstruments = std::make_unique<InstrumentRepository>();
    m_depotCours = std::make_unique<CoursRepository>();
    m_serviceBourse = new BourseService(m_depotInstruments.get(), m_depotCours.get(), this);
    auto *bourse = new PageBourse(m_serviceBourse, m_serviceRecurrences, this);
    ajouterPage(bourse, IconesNavigation::Forme::Bourse);

    // Rapport mensuel PDF et sauvegarde de la base (page Parametres).
    m_constructeurRapport = std::make_unique<ConstructeurRapport>(
        m_serviceComptes.get(), m_serviceTransactions.get(), m_serviceCategories, m_serviceBudgets);
    m_sauvegardes = std::make_unique<SauvegardeService>();
    // Devises : conversion du FCFA vers toutes les monnaies (parites fixes et taux saisis).
    m_depotTaux = std::make_unique<TauxChangeRepository>();
    m_convertisseur = std::make_unique<ConvertisseurDevises>(m_depotTaux.get());
    auto *parametres = new PageParametres(m_constructeurRapport.get(), m_sauvegardes.get(),
                                          m_convertisseur.get(), m_serviceTransactions.get(), this);
    connect(parametres, &PageParametres::donneesReinitialisees,
            this, &MainWindow::rafraichirTout);
    connect(parametres, &PageParametres::visiteDemandee, this, &MainWindow::lancerVisite);
    ajouterPage(parametres, IconesNavigation::Forme::Parametres);

    connect(m_navigation, &QListWidget::currentRowChanged,
            this, &MainWindow::afficherPage);
    // Un lecteur d'ecran (UI Automation) selectionne l'element sans changer la ligne
    // courante : on aligne la ligne courante sur la selection pour changer de page.
    connect(m_navigation, &QListWidget::itemSelectionChanged, this, [this] {
        const QList<QListWidgetItem *> choisis = m_navigation->selectedItems();
        if (!choisis.isEmpty()) {
            const int ligne = m_navigation->row(choisis.first());
            if (ligne != m_navigation->currentRow()) {
                m_navigation->setCurrentRow(ligne);
            }
        }
    });
    m_navigation->setCurrentRow(0);

    construireVisite(tableauDeBord, comptes, transactions, categories, budgets, recurrences,
                     objectifs, bourse, parametres);
    installerRaccourcis(transactions, parametres);

    // Notifications Windows : on memorise l'etat actuel des budgets sans rien signaler,
    // puis chaque modification est comparee a cet etat.
    m_notifications->setIcon(IconesNavigation::logo());
    m_notifications->setToolTip(tr("Ca$hfl00d"));
    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        m_notifications->show();
    }
    for (const BudgetService::Suivi &suivi : m_serviceBudgets->suivi()) {
        m_etatsBudgets.insert(suivi.budgetId(), suivi.etat());
    }
    connect(transactions, &PageTransactions::transactionsModifiees,
            this, &MainWindow::verifierBudgets);
    connect(m_serviceBudgets, &BudgetService::donneesModifiees,
            this, &MainWindow::verifierBudgets);
    connect(m_serviceRecurrences, &RecurrenceService::echeancesGenerees,
            this, &MainWindow::signalerEcheances);

    // Echeances manquees pendant que l'application etait fermee, puis verification
    // toutes les heures (au cas ou l'application reste ouverte apres minuit).
    QTimer::singleShot(400, this, &MainWindow::genererEcheances);
    auto *minuterie = new QTimer(this);
    connect(minuterie, &QTimer::timeout, this, &MainWindow::genererEcheances);
    minuterie->start(60 * 60 * 1000);

    // Premier demarrage : la visite se lance d'elle-meme, une fois la fenetre affichee.
    if (!QSettings().value(QStringLiteral("visite/vue_v2"), false).toBool()) {
        QTimer::singleShot(700, this, &MainWindow::lancerVisite);
    }
}

// Defini ici, ou les types des repositories et services sont complets
// (necessaire pour detruire les std::unique_ptr).
MainWindow::~MainWindow()
{
    // Les membres std::unique_ptr (depots, services) sont detruits juste apres ce corps,
    // mais les enfants Qt (pages, visite, services QObject) ne le seraient qu'ensuite, par
    // ~QObject, en gardant des pointeurs vers eux. On detruit donc ces enfants d'abord.
    disconnect(m_navigation, nullptr, this, nullptr);
    qDeleteAll(findChildren<VisiteGuidee *>(QString(), Qt::FindDirectChildrenOnly));
    delete takeCentralWidget();   // pages et navigation
    for (QObject *service : std::initializer_list<QObject *>{
             m_serviceBourse, m_serviceObjectifs, m_serviceRecurrences, m_serviceVirements,
             m_serviceBudgets, m_serviceCategories}) {
        delete service;
    }
}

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
    m_navigation->setIconSize(QSize(20, 20));

    auto *boutonAide = new QPushButton(tr("?   Visite guidée"), barre);
    boutonAide->setObjectName(QStringLiteral("boutonAide"));
    boutonAide->setCursor(Qt::PointingHandCursor);
    connect(boutonAide, &QPushButton::clicked, this, &MainWindow::lancerVisite);

    auto *mentionQt = new QLabel(tr("Construit avec Qt %1").arg(QString::fromLatin1(qVersion())), barre);
    mentionQt->setObjectName(QStringLiteral("mentionQt"));

    auto *disposition = new QVBoxLayout(barre);
    disposition->setContentsMargins(14, 22, 14, 14);
    disposition->setSpacing(0);
    disposition->addWidget(logo);
    disposition->addWidget(sousTitre);
    disposition->addWidget(m_navigation, 1);
    disposition->addWidget(boutonAide);
    disposition->addWidget(mentionQt);
    return barre;
}

QRect MainWindow::zoneDe(const QWidget *widget) const
{
    if (!widget || !widget->isVisible()) {
        return QRect();
    }
    return QRect(widget->mapTo(this, QPoint(0, 0)), widget->size());
}

void MainWindow::construireVisite(PageBase *tableauDeBord, PageBase *comptes,
                                  PageBase *transactions, PageBase *categories,
                                  PageBase *budgets, PageBase *recurrences,
                                  PageBase *objectifs, PageBase *bourse, PageBase *parametres)
{
    // Ouvre une page depuis la visite, comme si l'utilisateur cliquait dans la navigation.
    const auto ouvrir = [this](PageBase *page) {
        return [this, page] { m_navigation->setCurrentRow(m_pages.indexOf(page)); };
    };
    // Cible un widget de la page d'apres son nom d'objet (bouton « Ajouter », « Filtres »...).
    // S'il est dans une zone defilante (Parametres, Objectifs), on le fait d'abord apparaitre.
    const auto element = [this](PageBase *page, const QString &nom) {
        return [this, page, nom] {
            QWidget *cible = page->findChild<QWidget *>(nom);
            for (QWidget *parent = cible ? cible->parentWidget() : nullptr; parent;
                 parent = parent->parentWidget()) {
                if (auto *defilement = qobject_cast<QScrollArea *>(parent)) {
                    defilement->ensureWidgetVisible(cible, 0, 24);
                    break;
                }
            }
            return zoneDe(cible);
        };
    };
    const auto rien = [] { return QRect(); };

    m_etapesVisite.clear();
    m_etapesVisite.append({tr("Bienvenue dans Ca$hfl00d"),
                           tr("Votre argent, enfin clair. Faisons le tour de l'application "
                              "en une minute. Utilisez les flèches du clavier ou les boutons."),
                           nullptr, rien});
    m_etapesVisite.append({tr("Votre navigation"),
                           tr("Chaque espace de l'application est ici. "
                              "Vous pouvez y revenir à tout moment."),
                           nullptr, [this] { return zoneDe(m_navigation); }});
    if (tableauDeBord) {
        m_etapesVisite.append({tr("Vos indicateurs du mois"),
                               tr("Revenus, dépenses, solde et budgets en alerte : l'essentiel "
                                  "de votre mois, mis à jour à chaque opération."),
                               ouvrir(tableauDeBord), [this, tableauDeBord] {
                                   QRect zone;
                                   const auto cartes = tableauDeBord->findChildren<QFrame *>(
                                       QStringLiteral("carteIndicateur"));
                                   for (const QFrame *carte : cartes) {
                                       zone = zone.united(zoneDe(carte));
                                   }
                                   return zone;
                               }});
    }
    m_etapesVisite.append({tr("Créez vos comptes"),
                           tr("Mobile money, épargne, portefeuille, banque : ajoutez chaque "
                              "endroit où se trouve votre argent, avec son solde de départ. "
                              "« Virements… » déplace l'argent de l'un à l'autre."),
                           ouvrir(comptes), element(comptes, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Enregistrez vos opérations"),
                           tr("Chaque revenu ou dépense est rattaché à un compte et à une "
                              "catégorie. Les soldes se mettent à jour automatiquement."),
                           ouvrir(transactions),
                           element(transactions, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Retrouvez n'importe quelle opération"),
                           tr("Filtrez par dates, compte, catégorie, type, montant ou mot-clé."),
                           ouvrir(transactions),
                           element(transactions, QStringLiteral("boutonFiltres"))});
    m_etapesVisite.append({tr("Exportez, importez"),
                           tr("Envoyez la liste affichée en CSV (Excel), JSON ou XML, ou importez "
                              "un relevé CSV : tout est vérifié avant l'ajout. Ctrl+E / Ctrl+I."),
                           ouvrir(transactions),
                           element(transactions, QStringLiteral("boutonExporter"))});
    m_etapesVisite.append({tr("Classez vos dépenses"),
                           tr("Les catégories organisent vos opérations. Donnez-leur une "
                              "couleur : elle apparaît dans les graphiques."),
                           ouvrir(categories),
                           element(categories, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Fixez vos limites"),
                           tr("Un budget plafonne les dépenses d'une ou plusieurs catégories. "
                              "À 80 %, puis au-delà de 100 %, une notification Windows vous "
                              "prévient."),
                           ouvrir(budgets), element(budgets, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Automatisez ce qui revient"),
                           tr("Loyer, salaire, abonnements, tontine : décrivez-les une fois. "
                              "Chaque échéance devient une transaction, même si l'application "
                              "était fermée ce jour-là."),
                           ouvrir(recurrences),
                           element(recurrences, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Visez un objectif"),
                           tr("Une moto, la rentrée, un fonds d'urgence : fixez un montant et une "
                              "date, Ca$hfl00d calcule combien mettre de côté chaque mois."),
                           ouvrir(objectifs),
                           element(objectifs, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Suivez la bourse"),
                           tr("Ajoutez une action ou un indice, importez son historique (CSV) ou "
                              "téléchargez-le. Ca$hfl00d affiche une fourchette de cours possibles, "
                              "vérifiée sur le passé, et vous propose un plan d'investissement à "
                              "long terme selon votre profil."),
                           ouvrir(bourse), element(bourse, QStringLiteral("boutonPrincipal"))});
    m_etapesVisite.append({tr("Votre bilan en PDF"),
                           tr("Choisissez un mois : Ca$hfl00d génère un rapport prêt à imprimer, "
                              "comparé au mois précédent. Raccourci : Ctrl+P."),
                           ouvrir(parametres), element(parametres, QStringLiteral("groupeRapport"))});
    m_etapesVisite.append({tr("Mettez vos données à l'abri"),
                           tr("Sauvegardez toute votre base dans un fichier et restaurez-la "
                              "quand vous voulez, même sur un autre ordinateur."),
                           ouvrir(parametres),
                           element(parametres, QStringLiteral("groupeSauvegarde"))});
    m_etapesVisite.append({tr("Toutes les devises du monde"),
                           tr("Votre patrimoine converti dans la monnaie de votre choix, et un "
                              "convertisseur pour plus de 150 devises. La parité FCFA/euro est "
                              "déjà intégrée."),
                           ouvrir(parametres),
                           element(parametres, QStringLiteral("groupeDevises"))});
    m_etapesVisite.append({tr("Protégez l'accès"),
                           tr("Ajoutez un code PIN : il sera demandé à chaque ouverture. Il n'est "
                              "jamais enregistré en clair."),
                           ouvrir(parametres),
                           element(parametres, QStringLiteral("groupeSecurite"))});
    m_etapesVisite.append({tr("Personnalisez"),
                           tr("Thème clair ou sombre, raccourcis clavier (F1 relance cette "
                              "visite) : tout se règle ici."),
                           ouvrir(parametres),
                           element(parametres, QStringLiteral("groupeApparence"))});
    m_etapesVisite.append({tr("Vous êtes prêt !"),
                           tr("Commencez par créer votre premier compte. Bonne gestion !"),
                           ouvrir(comptes), rien});
}

void MainWindow::genererEcheances()
{
    QStringList erreurs;
    try {
        m_serviceRecurrences->genererEcheances(QDate::currentDate(), &erreurs);
    } catch (const CashfloodException &exception) {
        erreurs.append(QString::fromStdString(exception.what()));
    }
    if (!erreurs.isEmpty()) {
        m_notifications->showMessage(tr("Opérations récurrentes"),
                                     tr("Certaines échéances n'ont pas pu être créées :\n%1")
                                         .arg(erreurs.join(QLatin1Char('\n'))),
                                     QSystemTrayIcon::Warning, 8000);
    }
}

void MainWindow::signalerEcheances(int nombre)
{
    // Les nouvelles transactions peuvent faire basculer un budget : on verifie d'abord,
    // puis toutes les pages se mettent a jour (soldes, tableau de bord, listes).
    verifierBudgets();
    for (PageBase *page : m_pages) {
        page->rafraichir();
    }
    m_notifications->showMessage(
        tr("Opérations récurrentes"),
        nombre == 1 ? tr("1 opération récurrente a été enregistrée automatiquement.")
                    : tr("%1 opérations récurrentes ont été enregistrées automatiquement.")
                          .arg(nombre),
        QSystemTrayIcon::Information, 6000);
}

void MainWindow::verifierBudgets()
{
    // Simple notification : une erreur de lecture ne doit ni planter ni interrompre
    // l'operation qui a declenche la verification (ajout, import...).
    QVector<BudgetService::Suivi> suivis;
    try {
        suivis = m_serviceBudgets->suivi();
    } catch (const CashfloodException &exception) {
        qWarning("Verification des budgets impossible : %s", exception.what());
        return;
    }

    QHash<int, EtatBudget> nouveauxEtats;
    for (const BudgetService::Suivi &suivi : suivis) {
        nouveauxEtats.insert(suivi.budgetId(), suivi.etat());
        const EtatBudget avant = m_etatsBudgets.value(suivi.budgetId(), EtatBudget::Ok);
        if (suivi.etat() == avant || suivi.etat() == EtatBudget::Ok) {
            continue;   // on ne previent que lorsqu'un budget se degrade
        }
        QString nom = tr("Budget");
        try {
            nom = m_serviceBudgets->budget(suivi.budgetId())->nom();
        } catch (const CashfloodException &) {
            // budget supprime entre-temps : on garde le nom generique
        }
        const int pourcentage = qRound(suivi.taux() * 100.0);

        if (suivi.etat() == EtatBudget::Depasse) {
            m_notifications->showMessage(
                tr("Budget « %1 » dépassé").arg(nom),
                tr("%1 FCFA dépensés, soit %2 % du plafond.")
                    .arg(QLocale().toString(suivi.depense())).arg(pourcentage),
                QSystemTrayIcon::Critical, 8000);
        } else if (avant == EtatBudget::Ok) {
            m_notifications->showMessage(
                tr("Budget « %1 » bientôt atteint").arg(nom),
                tr("Déjà %1 % du plafond consommé.").arg(pourcentage),
                QSystemTrayIcon::Warning, 8000);
        }
    }
    m_etatsBudgets = nouveauxEtats;
}

void MainWindow::cliquer(QWidget *page, const QString &nomBouton)
{
    if (!page) {
        return;
    }
    auto *bouton = page->findChild<QPushButton *>(nomBouton);
    if (bouton && bouton->isVisible() && bouton->isEnabled()) {
        bouton->click();
    }
}

void MainWindow::installerRaccourcis(QWidget *pageTransactions, QWidget *pageParametres)
{
    const auto raccourci = [this](const QString &touches, std::function<void()> action) {
        auto *nouveau = new QShortcut(QKeySequence(touches), this);
        connect(nouveau, &QShortcut::activated, this, std::move(action));
    };

    // Ctrl+1 a Ctrl+9 : acces direct aux pages, rappele dans l'info-bulle de chaque entree.
    for (int i = 0; i < m_pages.size() && i < 9; ++i) {
        raccourci(QStringLiteral("Ctrl+%1").arg(i + 1), [this, i] { m_navigation->setCurrentRow(i); });
        m_navigation->item(i)->setToolTip(QStringLiteral("Ctrl+%1").arg(i + 1));
    }
    const auto ouvrirTransactions = [this, pageTransactions] {
        m_navigation->setCurrentRow(m_pages.indexOf(static_cast<PageBase *>(pageTransactions)));
    };
    // Ctrl+N : « Ajouter » sur la page affichee (compte, transaction, categorie ou budget).
    raccourci(QStringLiteral("Ctrl+N"), [this] {
        cliquer(m_pile->currentWidget(), QStringLiteral("boutonPrincipal"));
    });
    raccourci(QStringLiteral("Ctrl+F"), [ouvrirTransactions, pageTransactions] {
        ouvrirTransactions();
        cliquer(pageTransactions, QStringLiteral("boutonFiltres"));
    });
    raccourci(QStringLiteral("Ctrl+E"), [ouvrirTransactions, pageTransactions] {
        ouvrirTransactions();
        cliquer(pageTransactions, QStringLiteral("boutonExporter"));
    });
    raccourci(QStringLiteral("Ctrl+I"), [ouvrirTransactions, pageTransactions] {
        ouvrirTransactions();
        cliquer(pageTransactions, QStringLiteral("boutonImporter"));
    });
    const auto ouvrirParametres = [this, pageParametres] {
        m_navigation->setCurrentRow(m_pages.indexOf(static_cast<PageBase *>(pageParametres)));
    };
    raccourci(QStringLiteral("Ctrl+P"), [ouvrirParametres, pageParametres] {
        ouvrirParametres();
        cliquer(pageParametres, QStringLiteral("boutonRapport"));
    });
    raccourci(QStringLiteral("Ctrl+S"), [ouvrirParametres, pageParametres] {
        ouvrirParametres();
        cliquer(pageParametres, QStringLiteral("boutonSauvegarde"));
    });
    raccourci(QStringLiteral("F1"), [this] { lancerVisite(); });
}

void MainWindow::lancerVisite()
{
    if (m_visiteEnCours || m_etapesVisite.isEmpty()) {
        return;
    }
    m_visiteEnCours = true;
    auto *visite = new VisiteGuidee(this, m_etapesVisite);
    connect(visite, &VisiteGuidee::terminee, this, [this](bool) {
        m_visiteEnCours = false;
        QSettings().setValue(QStringLiteral("visite/vue_v2"), true);
    });
    visite->demarrer();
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

void MainWindow::ajouterPage(PageBase *page, IconesNavigation::Forme icone)
{
    ThemeManager::harmoniser(page);
    // Meme alignement pour toutes les pages : c'est la zone de contenu qui porte les marges.
    if (QLayout *disposition = page->layout()) {
        disposition->setContentsMargins(0, 0, 0, 0);
    }
    m_pages.append(page);
    m_pile->addWidget(page);
    m_navigation->addItem(new QListWidgetItem(IconesNavigation::creer(icone), page->titre()));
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
    // Donnees remplacees (reinitialisation ou restauration) : on repart de l'etat
    // actuel des budgets sans envoyer de notification.
    m_etatsBudgets.clear();
    try {
        for (const BudgetService::Suivi &suivi : m_serviceBudgets->suivi()) {
            m_etatsBudgets.insert(suivi.budgetId(), suivi.etat());
        }
    } catch (const CashfloodException &exception) {
        qWarning("Lecture des budgets impossible : %s", exception.what());
    }
    // Une sauvegarde restauree peut avoir des echeances en retard.
    genererEcheances();
}
