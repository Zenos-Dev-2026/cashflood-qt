#include "ui/pages/pagetransactions.h"

#include "models/compte.h"
#include "models/transaction.h"
#include "models/transactionfactory.h"
#include "models/categorie.h"
#include "services/categorieservice.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"
#include "ui/dialogs/dialoguetransaction.h"
#include "ui/widgets/panneaurecherche.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace {

const QColor COULEUR_REVENU(0, 120, 0);
const QColor COULEUR_DEPENSE(180, 0, 0);

} // namespace

PageTransactions::PageTransactions(CompteService *comptes,
                                   TransactionService *transactions,
                                   CategorieService *categories,
                                   QWidget *parent)
    : PageBase(parent)
    , m_comptes(comptes)
    , m_transactions(transactions)
    , m_categories(categories)
    , m_recherche(new PanneauRecherche(this))
    , m_messageFiltre(new QLabel(this))
    , m_table(new QTableWidget(this))
    , m_boutonAjouter(new QPushButton(tr("Ajouter"), this))
    , m_boutonModifier(new QPushButton(tr("Modifier"), this))
    , m_boutonSupprimer(new QPushButton(tr("Supprimer"), this))
{
    m_table->setColumnCount(6);
    m_table->setHorizontalHeaderLabels({tr("Date"), tr("Libelle"), tr("Compte"),
                                        tr("Categorie"), tr("Type"), tr("Montant")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);

    QHBoxLayout *barre = new QHBoxLayout;
    barre->addWidget(m_boutonAjouter);
    barre->addStretch();
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->addWidget(m_recherche);
    principal->addWidget(m_messageFiltre);
    principal->addLayout(barre);
    principal->addWidget(m_table);

    m_messageFiltre->setStyleSheet(QStringLiteral("color: #b00000;"));
    m_messageFiltre->hide();

    connect(m_boutonAjouter, &QPushButton::clicked,
            this, &PageTransactions::ajouterTransaction);
    connect(m_boutonModifier, &QPushButton::clicked,
            this, &PageTransactions::modifierTransaction);
    connect(m_boutonSupprimer, &QPushButton::clicked,
            this, &PageTransactions::supprimerTransaction);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &PageTransactions::mettreAJourBoutons);
    connect(m_recherche, &PanneauRecherche::filtreChanged,
            this, &PageTransactions::appliquerFiltre);

    rafraichir();
}

QString PageTransactions::titre() const
{
    return tr("Transactions");
}

void PageTransactions::rafraichir()
{
    // Listes du panneau de recherche : signaux bloques pour ne pas relancer
    // la recherche pendant le remplissage.
    QVector<QPair<int, QString>> comptes;
    for (const ComptePtr &compte : m_comptes->comptes()) {
        comptes.append(qMakePair(compte->id(), compte->nom()));
    }
    QVector<QPair<int, QString>> categories;
    for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
        categories.append(qMakePair(categorie->id(), categorie->nom()));
    }
    m_recherche->blockSignals(true);
    m_recherche->setComptes(comptes);
    m_recherche->setCategories(categories);
    m_recherche->blockSignals(false);
    m_filtre = m_recherche->filtre();

    remplirTable();
}

void PageTransactions::appliquerFiltre(const FiltreTransaction &filtre)
{
    QString erreur;
    if (!filtre.estCoherent(&erreur)) {
        m_messageFiltre->setText(erreur);
        m_messageFiltre->show();
        return;
    }
    m_messageFiltre->hide();
    m_filtre = filtre;
    remplirTable();
}

void PageTransactions::remplirTable()
{
    const int selection = idSelectionne();

    QHash<int, QString> nomsCategories;
    for (const std::shared_ptr<Categorie> &categorie : m_categories->categories()) {
        nomsCategories.insert(categorie->id(), categorie->nom());
    }

    QVector<TransactionPtr> liste;
    for (const TransactionPtr &transaction : m_transactions->transactions()) {
        if (m_filtre.estVide() || m_filtre.correspond(*transaction)) {
            liste.append(transaction);
        }
    }
    m_table->setRowCount(liste.size());

    for (int ligne = 0; ligne < liste.size(); ++ligne) {
        const TransactionPtr &transaction = liste.at(ligne);

        QTableWidgetItem *itemDate =
            new QTableWidgetItem(transaction->date().toString(QStringLiteral("dd/MM/yyyy")));
        itemDate->setData(Qt::UserRole, transaction->id());
        m_table->setItem(ligne, 0, itemDate);

        m_table->setItem(ligne, 1, new QTableWidgetItem(transaction->libelle()));

        const ComptePtr compte = m_comptes->compte(transaction->compteId());
        m_table->setItem(ligne, 2,
                         new QTableWidgetItem(compte ? compte->nom() : tr("(supprime)")));

        m_table->setItem(ligne, 3,
                         new QTableWidgetItem(nomsCategories.value(transaction->categorieId(),
                                                                   tr("(inconnue)"))));

        m_table->setItem(ligne, 4,
                         new QTableWidgetItem(transaction->libelleType()));

        // Le signe vient du polymorphisme : Revenu renvoie +montant,
        // Depense renvoie -montant. L'interface ne teste jamais le type.
        const qint64 impact = transaction->impactSur(transaction->compteId());

        QTableWidgetItem *itemMontant =
            new QTableWidgetItem(tr("%1 FCFA").arg(impact));
        itemMontant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        itemMontant->setForeground(impact < 0 ? COULEUR_DEPENSE : COULEUR_REVENU);
        m_table->setItem(ligne, 5, itemMontant);
    }

    selectionnerId(selection);
    mettreAJourBoutons();
}

void PageTransactions::ajouterTransaction()
{
    const QVector<ComptePtr> comptes = m_comptes->comptes();
    if (comptes.isEmpty()) {
        QMessageBox::information(
            this,
            tr("Aucun compte"),
            tr("Ajoutez d'abord un compte avant de saisir une transaction."));
        return;
    }

    DialogueTransaction dialogue(comptes, this);
    dialogue.definirCategories(m_categories->categories());
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    const TransactionPtr nouvelle = TransactionFactory::creer(
        dialogue.type(), 0, dialogue.compteId(), dialogue.categorieId(),
        dialogue.montant(), dialogue.date(), dialogue.libelle());

    QString erreur;
    if (!m_transactions->ajouter(nouvelle, &erreur)) {
        QMessageBox::warning(this, tr("Ajout impossible"), erreur);
        return;
    }

    rafraichir();
}

void PageTransactions::modifierTransaction()
{
    const int id = idSelectionne();
    TransactionPtr transaction = m_transactions->transaction(id);
    if (!transaction) {
        return;
    }

    DialogueTransaction dialogue(m_comptes->comptes(), this);
    dialogue.definirCategories(m_categories->categories());
    dialogue.charger(transaction);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    transaction->setCompteId(dialogue.compteId());
    transaction->setCategorieId(dialogue.categorieId());
    transaction->setMontant(dialogue.montant());
    transaction->setDate(dialogue.date());
    transaction->setLibelle(dialogue.libelle());

    QString erreur;
    if (!m_transactions->modifier(transaction, &erreur)) {
        QMessageBox::warning(this, tr("Modification impossible"), erreur);
        return;
    }

    rafraichir();
}

void PageTransactions::supprimerTransaction()
{
    const int id = idSelectionne();
    const TransactionPtr transaction = m_transactions->transaction(id);
    if (!transaction) {
        return;
    }

    // Meme choix que pour les comptes : boutons en francais.
    QMessageBox boite(this);
    boite.setWindowTitle(tr("Supprimer la transaction"));
    boite.setIcon(QMessageBox::Question);
    boite.setText(tr("Supprimer definitivement \"%1\" du %2 ?")
                      .arg(transaction->libelle(),
                           transaction->date().toString(QStringLiteral("dd/MM/yyyy"))));

    QPushButton *oui = boite.addButton(tr("Oui"), QMessageBox::AcceptRole);
    QPushButton *non = boite.addButton(tr("Non"), QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();

    if (boite.clickedButton() != oui) {
        return;
    }

    m_transactions->supprimer(id);
    rafraichir();
}

void PageTransactions::mettreAJourBoutons()
{
    const bool actif = idSelectionne() > 0;

    m_boutonModifier->setEnabled(actif);
    m_boutonSupprimer->setEnabled(actif);
}

int PageTransactions::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0) {
        return 0;
    }

    QTableWidgetItem *item = m_table->item(ligne, 0);
    return item ? item->data(Qt::UserRole).toInt() : 0;
}

void PageTransactions::selectionnerId(int id)
{
    for (int ligne = 0; ligne < m_table->rowCount(); ++ligne) {
        QTableWidgetItem *item = m_table->item(ligne, 0);
        if (item && item->data(Qt::UserRole).toInt() == id) {
            m_table->selectRow(ligne);
            return;
        }
    }

    m_table->clearSelection();
}
