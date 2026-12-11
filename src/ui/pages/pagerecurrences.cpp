#include "ui/pages/pagerecurrences.h"

#include "core/cashfloodexception.h"
#include "models/categorie.h"
#include "models/compte.h"
#include "models/recurrence.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/recurrenceservice.h"
#include "ui/dialogs/dialoguerecurrence.h"
#include "ui/theme/thememanager.h"
#include "ui/widgets/carteindicateur.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <exception>

namespace {
enum Colonne { LIBELLE, MONTANT, FREQUENCE, COMPTE, CATEGORIE, PROCHAINE, ETAT, NB_COLONNES };

QString montantTexte(qint64 montant)
{
    QString chiffres = QString::number(montant);
    for (int i = chiffres.size() - 3; i > 0; i -= 3) {
        chiffres.insert(i, QChar(0x00A0));
    }
    return chiffres + QStringLiteral(" FCFA");
}
} // namespace

PageRecurrences::PageRecurrences(RecurrenceService *recurrences, CompteService *comptes,
                                 CategorieService *categories, QWidget *parent)
    : PageBase(parent),
      m_recurrences(recurrences),
      m_comptes(comptes),
      m_categories(categories),
      m_carteEntrees(new CarteIndicateur(tr("Entrées par mois"), tr("FCFA"), this)),
      m_carteSorties(new CarteIndicateur(tr("Sorties par mois"), tr("FCFA"), this)),
      m_carteReste(new CarteIndicateur(tr("Reste chaque mois"), tr("FCFA"), this)),
      m_table(new QTableWidget(this)),
      m_vide(new QLabel(this)),
      m_boutonAjouter(new QPushButton(tr("Ajouter"), this)),
      m_boutonModifier(new QPushButton(tr("Modifier"), this)),
      m_boutonSuspendre(new QPushButton(tr("Suspendre"), this)),
      m_boutonSupprimer(new QPushButton(tr("Supprimer"), this))
{
    m_carteSorties->definirAccent(CarteIndicateur::Accent::Pine);

    m_table->setColumnCount(NB_COLONNES);
    m_table->setHorizontalHeaderLabels({tr("Libellé"), tr("Montant"), tr("Fréquence"),
                                        tr("Compte"), tr("Catégorie"), tr("Prochaine échéance"),
                                        tr("État")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(LIBELLE, QHeaderView::Stretch);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    m_vide->setWordWrap(true);
    m_vide->setAlignment(Qt::AlignCenter);
    m_vide->setObjectName(QStringLiteral("detailIndicateur"));
    m_vide->setText(tr("Aucune opération récurrente pour l'instant.\n"
                       "Ajoutez votre loyer, votre salaire, vos abonnements ou votre tontine : "
                       "Ca$hfl00d les enregistrera tout seul à chaque échéance, même si "
                       "l'application était fermée ce jour-là."));

    auto *cartes = new QHBoxLayout();
    cartes->setSpacing(14);
    cartes->addWidget(m_carteEntrees);
    cartes->addWidget(m_carteSorties);
    cartes->addWidget(m_carteReste);

    auto *barre = new QHBoxLayout();
    barre->addWidget(m_boutonAjouter);
    barre->addStretch();
    barre->addWidget(m_boutonSuspendre);
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);

    auto *principal = new QVBoxLayout(this);
    principal->setContentsMargins(0, 0, 0, 0);
    principal->addLayout(cartes);
    principal->addSpacing(6);
    principal->addLayout(barre);
    principal->addWidget(m_table, 1);
    principal->addWidget(m_vide, 1);

    connect(m_boutonAjouter, &QPushButton::clicked, this, &PageRecurrences::ajouter);
    connect(m_boutonModifier, &QPushButton::clicked, this, &PageRecurrences::modifier);
    connect(m_boutonSuspendre, &QPushButton::clicked, this, &PageRecurrences::basculer);
    connect(m_boutonSupprimer, &QPushButton::clicked, this, &PageRecurrences::supprimer);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &PageRecurrences::mettreAJourBoutons);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { modifier(); });

    rafraichir();
}

QString PageRecurrences::titre() const
{
    return tr("Récurrences");
}

void PageRecurrences::rafraichir()
{
    const int selection = idSelectionne();
    QVector<RecurrencePtr> liste;
    QHash<int, QString> nomsComptes;
    QHash<int, QString> nomsCategories;
    qint64 entrees = 0;
    qint64 sorties = 0;
    try {
        liste = m_recurrences->recurrences();
        for (const ComptePtr &compte : m_comptes->comptes()) {
            if (compte) {
                nomsComptes.insert(compte->id(), compte->nom());
            }
        }
        for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
            if (categorie) {
                nomsCategories.insert(categorie->id(), categorie->nom());
            }
        }
        entrees = m_recurrences->totalMensuel(TypeTransaction::Revenu);
        sorties = m_recurrences->totalMensuel(TypeTransaction::Depense);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Lecture impossible"), exception);
    }

    m_carteEntrees->definirValeur(entrees);
    m_carteSorties->definirValeur(sorties);
    m_carteReste->definirValeur(entrees - sorties);
    m_carteReste->definirAccent(entrees - sorties >= 0 ? CarteIndicateur::Accent::Neon
                                                       : CarteIndicateur::Accent::Danger);
    int actives = 0;
    for (const RecurrencePtr &recurrence : liste) {
        actives += (recurrence && recurrence->estActive() && !recurrence->estTerminee()) ? 1 : 0;
    }
    m_carteEntrees->definirDetail(tr("revenus réguliers, ramenés au mois"));
    m_carteSorties->definirDetail(tr("charges fixes, ramenées au mois"));
    m_carteReste->definirDetail(tr("%1 opération(s) active(s)").arg(actives));

    const ThemeManager &theme = ThemeManager::instance();
    const QColor gris = theme.couleurTexteDoux();
    m_table->setRowCount(liste.size());
    for (int ligne = 0; ligne < liste.size(); ++ligne) {
        const RecurrencePtr &recurrence = liste.at(ligne);
        const bool revenu = recurrence->type() == TypeTransaction::Revenu;
        const QDate prochaine = recurrence->prochaineEcheance();

        QString etat = tr("Active");
        if (recurrence->estTerminee()) {
            etat = tr("Terminée");
        } else if (!recurrence->estActive()) {
            etat = tr("Suspendue");
        }

        auto *libelle = new QTableWidgetItem(recurrence->libelle());
        libelle->setData(Qt::UserRole, recurrence->id());
        libelle->setToolTip(tr("%n opération(s) déjà enregistrée(s)", "",
                               recurrence->nombreGenerees()));
        auto *montant = new QTableWidgetItem(
            (revenu ? QStringLiteral("+ ") : QStringLiteral("- ")) + montantTexte(recurrence->montant()));
        montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        montant->setForeground(QBrush(revenu ? theme.couleurRevenu() : theme.couleurDanger()));

        QVector<QTableWidgetItem *> cellules{
            libelle,
            montant,
            new QTableWidgetItem(Recurrence::nomFrequence(recurrence->frequence())),
            new QTableWidgetItem(nomsComptes.value(recurrence->compteId(), tr("(supprimé)"))),
            new QTableWidgetItem(nomsCategories.value(recurrence->categorieId(), tr("(supprimée)"))),
            new QTableWidgetItem(prochaine.isValid()
                                     ? prochaine.toString(QStringLiteral("dd/MM/yyyy"))
                                     : QStringLiteral("—")),
            new QTableWidgetItem(etat)};
        for (int colonne = 0; colonne < cellules.size(); ++colonne) {
            if (!recurrence->estActive() || recurrence->estTerminee()) {
                cellules[colonne]->setForeground(QBrush(gris));
            }
            m_table->setItem(ligne, colonne, cellules[colonne]);
        }
        if (recurrence->id() == selection) {
            m_table->selectRow(ligne);
        }
    }

    m_table->setVisible(!liste.isEmpty());
    m_vide->setVisible(liste.isEmpty());
    mettreAJourBoutons();
}

int PageRecurrences::idSelectionne() const
{
    const QList<QTableWidgetItem *> selection = m_table->selectedItems();
    if (selection.isEmpty()) {
        return 0;
    }
    const QTableWidgetItem *premiere = m_table->item(selection.first()->row(), LIBELLE);
    return premiere ? premiere->data(Qt::UserRole).toInt() : 0;
}

void PageRecurrences::mettreAJourBoutons()
{
    const int id = idSelectionne();
    m_boutonModifier->setEnabled(id > 0);
    m_boutonSupprimer->setEnabled(id > 0);
    m_boutonSuspendre->setEnabled(id > 0);
    bool active = true;
    if (id > 0) {
        const QTableWidgetItem *etat = m_table->item(m_table->currentRow(), ETAT);
        active = !etat || etat->text() != tr("Suspendue");
    }
    m_boutonSuspendre->setText(active ? tr("Suspendre") : tr("Reprendre"));
}

void PageRecurrences::ajouter()
{
    try {
        DialogueRecurrence dialogue(m_comptes->comptes(), m_categories->categories(), this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Recurrence nouvelle = dialogue.recurrence();
        m_recurrences->ajouter(nouvelle);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Ajout impossible"), exception);
        return;
    }
    genererEtInformer();
}

void PageRecurrences::modifier()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }
    try {
        const RecurrencePtr existante = m_recurrences->recurrence(id);
        if (!existante) {
            rafraichir();
            return;
        }
        DialogueRecurrence dialogue(m_comptes->comptes(), m_categories->categories(), this);
        dialogue.charger(existante);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Recurrence modifiee = dialogue.recurrence(id, existante->nombreGenerees(),
                                                  existante->estActive());
        m_recurrences->modifier(modifiee);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Modification impossible"), exception);
        return;
    }
    genererEtInformer();
}

void PageRecurrences::basculer()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }
    try {
        m_recurrences->basculerActivation(id);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Changement impossible"), exception);
        return;
    }
    genererEtInformer();
}

void PageRecurrences::supprimer()
{
    const int id = idSelectionne();
    if (id <= 0) {
        return;
    }
    const auto reponse = QMessageBox::question(
        this, tr("Supprimer l'opération récurrente"),
        tr("Plus aucune opération ne sera créée pour « %1 ».\n"
           "Les opérations déjà enregistrées sont conservées.\n\nSupprimer ?")
            .arg(m_table->item(m_table->currentRow(), LIBELLE)->text()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }
    try {
        m_recurrences->supprimer(id);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Suppression impossible"), exception);
    }
    rafraichir();
}

void PageRecurrences::genererEtInformer()
{
    QStringList erreurs;
    try {
        m_recurrences->genererEcheances(QDate::currentDate(), &erreurs);
    } catch (const std::exception &exception) {
        afficherErreur(tr("Échéances non créées"), exception);
    }
    if (!erreurs.isEmpty()) {
        QMessageBox::warning(this, tr("Échéances non créées"), erreurs.join(QLatin1Char('\n')));
    }
    rafraichir();
}

void PageRecurrences::afficherErreur(const QString &titre, const std::exception &exception)
{
    QMessageBox::warning(this, titre, QString::fromUtf8(exception.what()));
}
