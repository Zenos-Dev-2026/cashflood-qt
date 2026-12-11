#include "pagebudgets.h"

#include "dialoguebudget.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/messagetablevide.h"
#include "exceptions.h"

#include <QBrush>
#include <QColor>
#include <QDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QStringList>
#include <QVBoxLayout>

#include <Qt>

namespace {
const int COLONNE_NOM = 0;
const int COLONNE_PERIODE = 1;
const int COLONNE_DEBUT = 2;
const int COLONNE_CATEGORIES = 3;
const int COLONNE_DEPENSE = 4;
const int COLONNE_ETAT = 5;
const int COLONNE_BARRE = 6;
} // namespace

/** @brief Construit le tableau des budgets et relie les actions au service. */
PageBudgets::PageBudgets(BudgetService *service,
                         CategorieService *categories,
                         QWidget *parent)
    : PageBase(parent),
      m_service(service),
      m_serviceCategories(categories),
      m_tableau(new QTableWidget(this))
{
    m_tableau->setColumnCount(7);
    m_tableau->setHorizontalHeaderLabels(QStringList()
                                         << tr("Nom") << tr("Période") << tr("Début")
                                         << tr("Catégories") << tr("Dépensé") << tr("État")
                                         << tr("Consommation"));
    m_tableau->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tableau->horizontalHeader()->setMinimumSectionSize(90);
    m_tableau->horizontalHeader()->setSectionResizeMode(COLONNE_BARRE, QHeaderView::ResizeToContents);
    m_tableau->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableau->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableau->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *boutonAjouter = new QPushButton(tr("Ajouter"), this);
    auto *boutonModifier = new QPushButton(tr("Modifier"), this);
    auto *boutonSupprimer = new QPushButton(tr("Supprimer"), this);
    connect(boutonAjouter, &QPushButton::clicked, this, &PageBudgets::ajouter);
    connect(boutonModifier, &QPushButton::clicked, this, &PageBudgets::modifier);
    connect(boutonSupprimer, &QPushButton::clicked, this, &PageBudgets::supprimer);

    auto *actions = new QHBoxLayout();
    actions->addWidget(boutonAjouter);
    actions->addWidget(boutonModifier);
    actions->addWidget(boutonSupprimer);
    actions->addStretch();

    auto *principal = new QVBoxLayout(this);
    principal->addLayout(actions);
    principal->addWidget(m_tableau);
    MessageTableVide::installer(
        m_tableau, tr("Aucun budget pour l'instant.\nFixez un plafond de dépenses pour une ou "
                      "plusieurs catégories avec « Ajouter » : Ca$hfl00d vous prévient quand il "
                      "approche."));

    if (m_service) {
        connect(m_service, &BudgetService::donneesModifiees, this, &PageBudgets::rafraichir);
    }
    if (m_serviceCategories) {
        connect(m_serviceCategories, &CategorieService::donneesModifiees,
                this, &PageBudgets::rafraichir);
    }
    rafraichir();
}

QString PageBudgets::titre() const
{
    return tr("Budgets");
}

void PageBudgets::rafraichir()
{
    if (!m_service) {
        return;
    }
    try {
        const QVector<std::shared_ptr<Budget> > liste = m_service->budgets();
        m_tableau->setRowCount(liste.size());

        for (int i = 0; i < liste.size(); ++i) {
            if (!liste.at(i)) {
                continue;
            }
            const Budget &budget = *liste.at(i);
            const qint64 depense = m_service->depenses(budget);
            const EtatBudget etat = budget.etat(depense);
            const int pourcentage = static_cast<int>(budget.taux(depense) * 100.0 + 0.5);

            auto *nom = new QTableWidgetItem(budget.nom());
            nom->setData(Qt::UserRole, budget.id());

            const ThemeManager &theme = ThemeManager::instance();
            QColor couleur(ThemeManager::NEON);
            if (etat == EtatBudget::Depasse) {
                couleur = theme.couleurDanger();
            } else if (etat == EtatBudget::Alerte) {
                couleur = theme.couleurAlerte();
            }
            auto *etatItem = new QTableWidgetItem(Budget::etatVersTexte(etat));
            etatItem->setBackground(QBrush(couleur));
            // Texte fonce ou blanc selon l'aplat : toujours au moins 4,5:1.
            etatItem->setForeground(QBrush(ThemeManager::couleurTexteSur(couleur)));

            m_tableau->setItem(i, COLONNE_NOM, nom);
            m_tableau->setItem(i, COLONNE_PERIODE,
                               new QTableWidgetItem(Budget::periodeVersTexte(budget.periode())));
            m_tableau->setItem(i, COLONNE_DEBUT,
                               new QTableWidgetItem(budget.dateDebut().toString(QStringLiteral("dd/MM/yyyy"))));
            m_tableau->setItem(i, COLONNE_CATEGORIES,
                               new QTableWidgetItem(QString::number(budget.categorieIds().size())));
            m_tableau->setItem(i, COLONNE_DEPENSE,
                               new QTableWidgetItem(QLocale().toString(depense)));
            m_tableau->setItem(i, COLONNE_ETAT, etatItem);

            auto *barre = new QProgressBar(m_tableau);
            barre->setRange(0, 100);
            barre->setValue(qMin(pourcentage, 100));
            barre->setFormat(QStringLiteral("%1 %").arg(pourcentage));
            barre->setStyleSheet(QStringLiteral("QProgressBar::chunk { background-color: %1; }")
                                     .arg(couleur.name()));
            m_tableau->setIndexWidget(m_tableau->model()->index(i, COLONNE_BARRE), barre);
        }
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Chargement impossible"),
                             QString::fromUtf8(erreur.what()));
    }
}

void PageBudgets::ajouter()
{
    if (!m_service) {
        return;
    }
    try {
        const QVector<std::shared_ptr<Categorie> > categories =
            m_serviceCategories ? m_serviceCategories->categories()
                                : QVector<std::shared_ptr<Categorie> >();
        DialogueBudget dialogue(Budget(), categories, this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Budget budget = dialogue.budget();
        m_service->ajouter(budget);
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Ajout impossible"), QString::fromUtf8(erreur.what()));
    }
}

void PageBudgets::modifier()
{
    if (!m_service || budgetSelectionne() <= 0) {
        return;
    }
    try {
        const std::shared_ptr<Budget> actuel = m_service->budget(budgetSelectionne());
        const QVector<std::shared_ptr<Categorie> > categories =
            m_serviceCategories ? m_serviceCategories->categories()
                                : QVector<std::shared_ptr<Categorie> >();
        DialogueBudget dialogue(*actuel, categories, this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Budget modifie = dialogue.budget();
        m_service->modifier(modifie);
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Modification impossible"), QString::fromUtf8(erreur.what()));
    }
}

void PageBudgets::supprimer()
{
    if (!m_service || budgetSelectionne() <= 0) {
        return;
    }
    try {
        const std::shared_ptr<Budget> cible = m_service->budget(budgetSelectionne());
        if (QMessageBox::question(this, tr("Confirmation"),
                                  tr("Supprimer le budget « %1 » ?").arg(cible->nom()))
            != QMessageBox::Yes) {
            return;
        }
        m_service->supprimer(cible->id());
    } catch (const CashfloodException &erreur) {
        QMessageBox::warning(this, tr("Suppression impossible"), QString::fromUtf8(erreur.what()));
    }
}

int PageBudgets::budgetSelectionne() const
{
    const int ligne = m_tableau->currentRow();
    if (ligne < 0) {
        return 0;
    }
    const QTableWidgetItem *item = m_tableau->item(ligne, COLONNE_NOM);
    return item ? item->data(Qt::UserRole).toInt() : 0;
}
