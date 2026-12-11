#include "pagetableaudebord.h"

#include "cartebudget.h"
#include "ui/widgets/carteindicateur.h"
#include "exceptions.h"
#include "ui/theme/thememanager.h"

#include <QAbstractAxis>
#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QChart>
#include <QChartView>
#include <QColor>
#include <QDate>
#include <QHBoxLayout>
#include <QHash>
#include <QLayoutItem>
#include <QLegend>
#include <QLocale>
#include <QMessageBox>
#include <QPainter>
#include <QPieSeries>
#include <QPieSlice>
#include <QStringList>
#include <QValueAxis>

#include <Qt>

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
using Chart = QChart;
using PieSeries = QPieSeries;
using PieSlice = QPieSlice;
using BarSeries = QBarSeries;
using BarSetType = QBarSet;
using BarCategoryAxis = QBarCategoryAxis;
using ValueAxis = QValueAxis;
using AbstractAxis = QAbstractAxis;
#else
using Chart = QtCharts::QChart;
using PieSeries = QtCharts::QPieSeries;
using PieSlice = QtCharts::QPieSlice;
using BarSeries = QtCharts::QBarSeries;
using BarSetType = QtCharts::QBarSet;
using BarCategoryAxis = QtCharts::QBarCategoryAxis;
using ValueAxis = QtCharts::QValueAxis;
using AbstractAxis = QtCharts::QAbstractAxis;
#endif

/** @brief Construit les deux graphiques, les cartes et le resume. */
PageTableauDeBord::PageTableauDeBord(BudgetService *budgets,
                                     CategorieService *categories,
                                     QWidget *parent)
    : PageBase(parent),
      m_serviceBudgets(budgets),
      m_serviceCategories(categories),
      m_carteRevenus(new CarteIndicateur(tr("Revenus du mois"), tr("FCFA"), this)),
      m_carteDepenses(new CarteIndicateur(tr("Dépenses du mois"), tr("FCFA"), this)),
      m_carteSolde(new CarteIndicateur(tr("Solde du mois"), tr("FCFA"), this)),
      m_carteBudgets(new CarteIndicateur(tr("Budgets en alerte"), QString(), this)),
      m_onglets(new QTabWidget(this)),
      m_vueCamembert(new VueGraphique(this)),
      m_vueBudgets(new VueGraphique(this)),
      m_defilement(new QScrollArea(this)),
      m_conteneurCartes(new QWidget(this)),
      m_dispositionCartes(new QVBoxLayout(m_conteneurCartes)),
      m_cartes()
{
    m_vueCamembert->setRenderHint(QPainter::Antialiasing);
    m_vueBudgets->setRenderHint(QPainter::Antialiasing);
    m_vueCamembert->chart()->setTitle(tr("Dépenses du mois par catégorie"));
    m_vueBudgets->chart()->setTitle(tr("Consommation des budgets"));

    m_onglets->addTab(m_vueCamembert, tr("Dépenses"));
    m_onglets->addTab(m_vueBudgets, tr("Budgets"));

    m_aucunBudget = new QLabel(tr("Aucun budget à suivre.\nCréez-en un dans la page Budgets "
                                  "pour voir ici sa consommation."),
                               m_conteneurCartes);
    m_aucunBudget->setObjectName(QStringLiteral("detailIndicateur"));
    m_aucunBudget->setAlignment(Qt::AlignCenter);
    m_aucunBudget->setWordWrap(true);
    m_defilement->setWidgetResizable(true);
    m_defilement->setWidget(m_conteneurCartes);

    // Ligne d'indicateurs : le premier regard sur la page.
    auto *indicateurs = new QHBoxLayout();
    indicateurs->setSpacing(16);
    indicateurs->addWidget(m_carteRevenus);
    indicateurs->addWidget(m_carteDepenses);
    indicateurs->addWidget(m_carteSolde);
    indicateurs->addWidget(m_carteBudgets);
    m_carteDepenses->definirAccent(CarteIndicateur::Accent::Pine);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->setSpacing(14);
    principal->addLayout(indicateurs);
    principal->addWidget(m_onglets, 2);
    auto *titreDetail = new QLabel(tr("Détail des budgets"), this);
    titreDetail->setObjectName(QStringLiteral("titreSection"));
    principal->addWidget(titreDetail);
    principal->addWidget(m_defilement, 1);

    // Les graphiques sont dessines en code : ils suivent le theme a chaque changement.
    connect(&ThemeManager::instance(), &ThemeManager::themeChange,
            this, [this](Theme) { rafraichir(); });

    if (m_serviceBudgets) {
        connect(m_serviceBudgets, &BudgetService::donneesModifiees,
                this, &PageTableauDeBord::rafraichir);
    }
    if (m_serviceCategories) {
        connect(m_serviceCategories, &CategorieService::donneesModifiees,
                this, &PageTableauDeBord::rafraichir);
    }
    rafraichir();
}

QString PageTableauDeBord::titre() const
{
    return tr("Tableau de bord");
}

void PageTableauDeBord::rafraichir()
{
    try {
        qint64 total = 0;
        qint64 revenus = 0;
        int nombreDepenses = 0;
        int nombreRevenus = 0;
        int budgetsDepasses = 0;
        int budgetsEnAlerte = 0;
        int nombreBudgets = 0;

        if (m_serviceCategories) {
            FiltreTransaction filtre;
            const QDate aujourdhui = QDate::currentDate();
            filtre.setDateDebut(QDate(aujourdhui.year(), aujourdhui.month(), 1));
            filtre.setDateFin(QDate(aujourdhui.year(), aujourdhui.month(),
                                    aujourdhui.daysInMonth()));
            const QVector<std::shared_ptr<Transaction> > transactions =
                m_serviceCategories->transactions(filtre);
            for (const std::shared_ptr<Transaction> &transaction : transactions) {
                if (!transaction) {
                    continue;
                }
                if (transaction->type() == TypeTransaction::Depense) {
                    total += transaction->montant();
                    ++nombreDepenses;
                } else {
                    revenus += transaction->montant();
                    ++nombreRevenus;
                }
            }
        }

        if (m_serviceBudgets) {
            for (const BudgetService::Suivi &suivi : m_serviceBudgets->suivi()) {
                ++nombreBudgets;
                if (suivi.etat() == EtatBudget::Depasse) {
                    ++budgetsDepasses;
                } else if (suivi.etat() == EtatBudget::Alerte) {
                    ++budgetsEnAlerte;
                }
            }
        }

        // Mois precedent, pour situer chaque chiffre : « ▲ 12 % par rapport a novembre ».
        qint64 revenusAvant = 0;
        qint64 depensesAvant = 0;
        const QDate debutMois(QDate::currentDate().year(), QDate::currentDate().month(), 1);
        const QDate debutAvant = debutMois.addMonths(-1);
        if (m_serviceCategories) {
            FiltreTransaction filtreAvant;
            filtreAvant.setDateDebut(debutAvant);
            filtreAvant.setDateFin(debutMois.addDays(-1));
            for (const std::shared_ptr<Transaction> &transaction :
                 m_serviceCategories->transactions(filtreAvant)) {
                if (transaction && transaction->type() == TypeTransaction::Depense) {
                    depensesAvant += transaction->montant();
                } else if (transaction) {
                    revenusAvant += transaction->montant();
                }
            }
        }
        const QString moisAvant = QLocale(QLocale::French).monthName(debutAvant.month());
        const auto evolution = [&moisAvant](qint64 maintenant, qint64 avant, int nombre,
                                            const QString &unite) {
            if (avant <= 0) {
                return tr("%1 %2 · rien en %3").arg(nombre).arg(unite, moisAvant);
            }
            const double ecart = 100.0 * static_cast<double>(maintenant - avant)
                                 / static_cast<double>(avant);
            const QString fleche = ecart >= 0 ? QStringLiteral("▲") : QStringLiteral("▼");
            return tr("%1 %2 % par rapport à %3")
                .arg(fleche).arg(qAbs(qRound64(ecart))).arg(moisAvant);
        };

        const qint64 solde = revenus - total;
        m_carteRevenus->definirValeur(revenus);
        m_carteRevenus->definirDetail(evolution(revenus, revenusAvant, nombreRevenus,
                                                tr("entrée(s)")));
        m_carteDepenses->definirValeur(total);
        m_carteDepenses->definirDetail(evolution(total, depensesAvant, nombreDepenses,
                                                 tr("sortie(s)")));
        m_carteSolde->definirValeur(solde);
        m_carteSolde->definirDetail(solde >= 0 ? tr("Vous épargnez ce mois-ci")
                                               : tr("Vos dépenses dépassent vos revenus"));
        m_carteSolde->definirAccent(solde >= 0 ? CarteIndicateur::Accent::Neon
                                               : CarteIndicateur::Accent::Danger);
        m_carteBudgets->definirValeur(budgetsDepasses + budgetsEnAlerte);
        m_carteBudgets->definirDetail(tr("%1 dépassé(s) sur %2 budget(s)")
                                          .arg(budgetsDepasses).arg(nombreBudgets));
        m_carteBudgets->definirAccent(budgetsDepasses > 0 ? CarteIndicateur::Accent::Danger
                                      : budgetsEnAlerte > 0 ? CarteIndicateur::Accent::Alerte
                                                            : CarteIndicateur::Accent::Neon);

        rafraichirCamembert();
        rafraichirBudgets();
        rafraichirCartes();
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Tableau de bord indisponible"),
                             QString::fromUtf8(erreur.what()));
    }
}

void PageTableauDeBord::rafraichirCamembert()
{
    Chart *chart = m_vueCamembert->chart();
    chart->removeAllSeries();
    PieSeries *series = new PieSeries();
    QHash<int, QString> noms;
    QHash<int, QColor> couleurs;

    if (m_serviceCategories) {
        const QVector<std::shared_ptr<Categorie> > categories = m_serviceCategories->categories();
        for (const std::shared_ptr<Categorie> &categorie : categories) {
            if (categorie) {
                noms.insert(categorie->id(), categorie->nom());
                couleurs.insert(categorie->id(), categorie->couleur());
            }
        }
    }

    QHash<int, qint64> totaux;
    if (m_serviceCategories) {
        FiltreTransaction filtre;
        const QDate aujourdhui = QDate::currentDate();
        filtre.setDateDebut(QDate(aujourdhui.year(), aujourdhui.month(), 1));
        filtre.setDateFin(QDate(aujourdhui.year(), aujourdhui.month(),
                                aujourdhui.daysInMonth()));
        filtre.setType(TypeTransaction::Depense);
        const QVector<std::shared_ptr<Transaction> > transactions =
            m_serviceCategories->transactions(filtre);
        for (const std::shared_ptr<Transaction> &transaction : transactions) {
            if (transaction) {
                totaux[transaction->categorieId()] += transaction->montant();
            }
        }
    }

    const QVector<QColor> palette = ThemeManager::instance().paletteGraphiques();
    int rang = 0;
    for (auto it = totaux.constBegin(); it != totaux.constEnd(); ++it, ++rang) {
        PieSlice *tranche = series->append(noms.value(it.key(), tr("Sans categorie")),
                                           static_cast<qreal>(it.value()));
        tranche->setLabelVisible(totaux.size() <= 8);
        tranche->setLabelColor(ThemeManager::instance().couleurTexte());
        const QColor couleur = couleurs.value(it.key());
        // Couleur de la categorie si elle en a une, sinon palette aux couleurs de Qt.
        tranche->setColor(couleur.isValid() ? couleur : palette.at(rang % palette.size()));
    }

    chart->setTitle(totaux.isEmpty() ? tr("Aucune dépense ce mois-ci")
                                     : tr("Dépenses du mois par catégorie"));
    chart->addSeries(series);
    habillerGraphique(m_vueCamembert);
}

void PageTableauDeBord::rafraichirBudgets()
{
    auto *series = new BarSeries();
    auto *consommation = new BarSetType(tr("Consommation (%)"));
    QStringList libelles;
    double maximum = 100.0;
    bool depotDepasse = false;

    if (m_serviceBudgets) {
        const QVector<std::shared_ptr<Budget> > liste = m_serviceBudgets->budgets();
        for (const std::shared_ptr<Budget> &budgetItem : liste) {
            if (!budgetItem) {
                continue;
            }
            const qint64 depense = m_serviceBudgets->depenses(*budgetItem);
            const double pourcentage = budgetItem->taux(depense) * 100.0;
            *consommation << pourcentage;
            libelles << budgetItem->nom();
            maximum = qMax(maximum, pourcentage);
            if (budgetItem->etat(depense) == EtatBudget::Depasse) {
                depotDepasse = true;
            }
        }
    }
    consommation->setColor(depotDepasse ? ThemeManager::instance().couleurDanger()
                                        : QColor(ThemeManager::NEON));

    series->append(consommation);
    Chart *chart = m_vueBudgets->chart();
    chart->removeAllSeries();
    const QList<AbstractAxis *> anciensAxes = chart->axes();
    for (AbstractAxis *axe : anciensAxes) {
        chart->removeAxis(axe);
        axe->deleteLater();
    }
    chart->addSeries(series);

    auto *axeX = new BarCategoryAxis();
    axeX->append(libelles);
    chart->addAxis(axeX, Qt::AlignBottom);
    series->attachAxis(axeX);

    auto *axeY = new ValueAxis();
    axeY->setRange(0.0, maximum * 1.1);
    axeY->setTitleText(tr("% du plafond"));
    chart->addAxis(axeY, Qt::AlignLeft);
    series->attachAxis(axeY);
    habillerGraphique(m_vueBudgets);
}

void PageTableauDeBord::habillerGraphique(VueGraphique *vue)
{
    const ThemeManager &theme = ThemeManager::instance();
    Chart *chart = vue->chart();
    chart->setBackgroundBrush(theme.couleurSurface());
    chart->setTitleBrush(theme.couleurTexte());
    chart->legend()->setLabelColor(theme.couleurTexte());
    vue->setBackgroundBrush(theme.couleurSurface());

    const QList<AbstractAxis *> axes = chart->axes();
    for (AbstractAxis *axe : axes) {
        axe->setLabelsColor(theme.couleurTexte());
        axe->setTitleBrush(theme.couleurTexte());
        axe->setGridLineColor(theme.couleurGrille());
        axe->setLinePenColor(theme.couleurGrille());
    }
}

void PageTableauDeBord::rafraichirCartes()
{
    while (m_dispositionCartes->count() > 0) {
        QLayoutItem *item = m_dispositionCartes->takeAt(0);
        delete item;
    }
    qDeleteAll(m_cartes);
    m_cartes.clear();

    if (!m_serviceBudgets) {
        return;
    }
    const QVector<std::shared_ptr<Budget> > liste = m_serviceBudgets->budgets();
    m_aucunBudget->setVisible(liste.isEmpty());
    if (liste.isEmpty()) {
        m_dispositionCartes->addWidget(m_aucunBudget);
    }
    for (const std::shared_ptr<Budget> &budgetItem : liste) {
        if (!budgetItem) {
            continue;
        }
        auto *carte = new CarteBudget(m_conteneurCartes);
        carte->afficher(*budgetItem, m_serviceBudgets->depenses(*budgetItem));
        m_dispositionCartes->addWidget(carte);
        m_cartes.append(carte);
    }
    m_dispositionCartes->addStretch(1);
}
