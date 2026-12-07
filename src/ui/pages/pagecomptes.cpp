#include "ui/pages/pagecomptes.h"

#include "models/compte.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"
#include "ui/dialogs/dialoguecompte.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

PageComptes::PageComptes(CompteService *comptes,
                         TransactionService *transactions,
                         QWidget *parent)
    : PageBase(parent)
    , m_comptes(comptes)
    , m_transactions(transactions)
    , m_table(new QTableWidget(this))
    , m_boutonAjouter(new QPushButton(tr("Ajouter"), this))
    , m_boutonModifier(new QPushButton(tr("Modifier"), this))
    , m_boutonSupprimer(new QPushButton(tr("Supprimer"), this))
    , m_boutonMonter(new QPushButton(tr("Monter"), this))
    , m_boutonDescendre(new QPushButton(tr("Descendre"), this))
{
    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({tr("Nom"), tr("Type"), tr("Solde")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->verticalHeader()->setVisible(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QHBoxLayout *barre = new QHBoxLayout;
    barre->addWidget(m_boutonAjouter);
    barre->addStretch();
    barre->addWidget(m_boutonMonter);
    barre->addWidget(m_boutonDescendre);
    barre->addWidget(m_boutonModifier);
    barre->addWidget(m_boutonSupprimer);

    QVBoxLayout *principal = new QVBoxLayout(this);
    principal->addLayout(barre);
    principal->addWidget(m_table);

    connect(m_boutonAjouter, &QPushButton::clicked,
            this, &PageComptes::ajouterCompte);
    connect(m_boutonModifier, &QPushButton::clicked,
            this, &PageComptes::modifierCompte);
    connect(m_boutonSupprimer, &QPushButton::clicked,
            this, &PageComptes::supprimerCompte);
    connect(m_boutonMonter, &QPushButton::clicked,
            this, &PageComptes::monterCompte);
    connect(m_boutonDescendre, &QPushButton::clicked,
            this, &PageComptes::descendreCompte);
    connect(m_table, &QTableWidget::itemSelectionChanged,
            this, &PageComptes::mettreAJourBoutons);

    rafraichir();
}

QString PageComptes::titre() const
{
    return tr("Comptes");
}

void PageComptes::rafraichir()
{
    const int selection = idSelectionne();

    const QVector<ComptePtr> liste = m_comptes->comptes();
    m_table->setRowCount(liste.size());

    for (int ligne = 0; ligne < liste.size(); ++ligne) {
        const ComptePtr &compte = liste.at(ligne);

        QTableWidgetItem *itemNom = new QTableWidgetItem(compte->nom());
        itemNom->setData(Qt::UserRole, compte->id());
        m_table->setItem(ligne, 0, itemNom);

        m_table->setItem(ligne, 1,
                         new QTableWidgetItem(Compte::libelleType(compte->type())));

        QTableWidgetItem *itemSolde = new QTableWidgetItem(
            tr("%1 FCFA").arg(m_transactions->solde(compte->id())));
        itemSolde->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(ligne, 2, itemSolde);
    }

    selectionnerId(selection);
    mettreAJourBoutons();
}

void PageComptes::ajouterCompte()
{
    DialogueCompte dialogue(this);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    QString erreur;
    if (!m_comptes->ajouter(dialogue.nom(), dialogue.type(),
                            dialogue.soldeInitial(), &erreur)) {
        QMessageBox::warning(this, tr("Ajout impossible"), erreur);
        return;
    }

    rafraichir();
}

void PageComptes::modifierCompte()
{
    ComptePtr compte = m_comptes->compte(idSelectionne());
    if (!compte) {
        return;
    }

    DialogueCompte dialogue(this);
    dialogue.charger(compte);
    if (dialogue.exec() != QDialog::Accepted) {
        return;
    }

    compte->setNom(dialogue.nom());
    compte->setType(dialogue.type());
    compte->setSoldeInitial(dialogue.soldeInitial());

    QString erreur;
    if (!m_comptes->modifier(compte, &erreur)) {
        QMessageBox::warning(this, tr("Modification impossible"), erreur);
        return;
    }

    rafraichir();
}

void PageComptes::supprimerCompte()
{
    const int id = idSelectionne();
    ComptePtr compte = m_comptes->compte(id);
    if (!compte) {
        return;
    }

    const int liees = m_transactions->transactionsDuCompte(id).size();

    QString message = tr("Supprimer definitivement le compte \"%1\" ?").arg(compte->nom());
    if (liees > 0) {
        message += tr("\n\n%1 transaction(s) seront egalement supprimees.").arg(liees);
    }

    // Boutons ecrits a la main : les boutons standard (Yes / No) de Qt
    // s'affichent en anglais tant qu'aucun traducteur n'est charge.
    QMessageBox boite(this);
    boite.setWindowTitle(tr("Supprimer le compte"));
    boite.setIcon(QMessageBox::Question);
    boite.setText(message);

    QPushButton *oui = boite.addButton(tr("Oui"), QMessageBox::AcceptRole);
    QPushButton *non = boite.addButton(tr("Non"), QMessageBox::RejectRole);
    boite.setDefaultButton(non);
    boite.exec();

    if (boite.clickedButton() != oui) {
        return;
    }

    // Suppression en cascade : les transactions partent avec le compte,
    // sinon elles resteraient rattachees a un compte inexistant.
    m_transactions->supprimerDuCompte(id);
    m_comptes->supprimer(id);
    rafraichir();
}

void PageComptes::monterCompte()
{
    const int id = idSelectionne();
    if (m_comptes->monter(id)) {
        rafraichir();
        selectionnerId(id);
    }
}

void PageComptes::descendreCompte()
{
    const int id = idSelectionne();
    if (m_comptes->descendre(id)) {
        rafraichir();
        selectionnerId(id);
    }
}

void PageComptes::mettreAJourBoutons()
{
    const bool actif = idSelectionne() > 0;

    m_boutonModifier->setEnabled(actif);
    m_boutonSupprimer->setEnabled(actif);
    m_boutonMonter->setEnabled(actif);
    m_boutonDescendre->setEnabled(actif);
}

int PageComptes::idSelectionne() const
{
    const int ligne = m_table->currentRow();
    if (ligne < 0) {
        return 0;
    }

    QTableWidgetItem *item = m_table->item(ligne, 0);
    return item ? item->data(Qt::UserRole).toInt() : 0;
}

void PageComptes::selectionnerId(int id)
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
