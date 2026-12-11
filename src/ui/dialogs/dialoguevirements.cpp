#include "ui/dialogs/dialoguevirements.h"

#include "core/cashfloodexception.h"
#include "services/compteservice.h"
#include "services/transactionservice.h"
#include "services/virementservice.h"
#include "ui/dialogs/dialoguevirement.h"
#include "ui/theme/thememanager.h"

#include <QAbstractItemView>
#include <QHBoxLayout>
#include <QHash>
#include <QHeaderView>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

DialogueVirements::DialogueVirements(VirementService *virements, CompteService *comptes,
                                     const TransactionService *transactions, QWidget *parent)
    : QDialog(parent),
      m_virements(virements),
      m_comptes(comptes),
      m_transactions(transactions),
      m_table(new QTableWidget(this)),
      m_boutonAnnuler(new QPushButton(tr("Annuler le virement"), this))
{
    setWindowTitle(tr("Virements entre comptes"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

    m_table->setColumnCount(5);
    m_table->setHorizontalHeaderLabels(
        {tr("Date"), tr("Depuis"), tr("Vers"), tr("Montant"), tr("Libellé")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *nouveauVirement = new QPushButton(tr("Nouveau virement"), this);
    nouveauVirement->setProperty("role", QStringLiteral("principal"));
    auto *fermer = new QPushButton(tr("Fermer"), this);
    m_boutonAnnuler->setObjectName(QStringLiteral("boutonSuppression"));

    auto *barre = new QHBoxLayout();
    barre->addWidget(nouveauVirement);
    barre->addStretch();
    barre->addWidget(m_boutonAnnuler);
    barre->addWidget(fermer);

    auto *disposition = new QVBoxLayout(this);
    disposition->addLayout(barre);
    disposition->addWidget(m_table);

    connect(nouveauVirement, &QPushButton::clicked, this, &DialogueVirements::nouveau);
    connect(m_boutonAnnuler, &QPushButton::clicked, this, &DialogueVirements::annuler);
    connect(fermer, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_table, &QTableWidget::itemSelectionChanged, this,
            [this] { m_boutonAnnuler->setEnabled(!m_table->selectedItems().isEmpty()); });

    ThemeManager::harmoniser(this);
    resize(720, 420);
    rafraichir();
}

void DialogueVirements::rafraichir()
{
    try {
        QHash<int, QString> noms;
        for (const ComptePtr &compte : m_comptes->comptes()) {
            if (compte) {
                noms.insert(compte->id(), compte->nom());
            }
        }
        const QVector<VirementPtr> liste = m_virements->virements();
        const QLocale francais(QLocale::French);
        m_table->setRowCount(liste.size());
        for (int ligne = 0; ligne < liste.size(); ++ligne) {
            const VirementPtr &virement = liste.at(ligne);
            auto *date = new QTableWidgetItem(virement->date().toString(QStringLiteral("dd/MM/yyyy")));
            date->setData(Qt::UserRole, virement->id());
            auto *montant = new QTableWidgetItem(tr("%1 FCFA").arg(francais.toString(virement->montant())));
            montant->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            m_table->setItem(ligne, 0, date);
            m_table->setItem(ligne, 1, new QTableWidgetItem(noms.value(virement->compteSource())));
            m_table->setItem(ligne, 2, new QTableWidgetItem(noms.value(virement->compteDestination())));
            m_table->setItem(ligne, 3, montant);
            m_table->setItem(ligne, 4, new QTableWidgetItem(virement->libelle()));
        }
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Lecture impossible"), QString::fromStdString(exception.what()));
    }
    m_boutonAnnuler->setEnabled(!m_table->selectedItems().isEmpty());
}

void DialogueVirements::nouveau()
{
    try {
        DialogueVirement dialogue(m_comptes->comptes(), m_transactions, this);
        if (dialogue.exec() != QDialog::Accepted) {
            return;
        }
        Virement virement = dialogue.virement();
        m_virements->ajouter(virement);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Virement impossible"), QString::fromStdString(exception.what()));
        return;
    }
    rafraichir();
}

void DialogueVirements::annuler()
{
    const QList<QTableWidgetItem *> selection = m_table->selectedItems();
    if (selection.isEmpty()) {
        return;
    }
    const int ligne = selection.first()->row();
    const int id = m_table->item(ligne, 0)->data(Qt::UserRole).toInt();
    const auto reponse = QMessageBox::question(
        this, tr("Annuler le virement"),
        tr("Le virement de %1 sera annulé et les deux soldes reviendront à leur valeur "
           "d'avant. Continuer ?").arg(m_table->item(ligne, 3)->text()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reponse != QMessageBox::Yes) {
        return;
    }
    try {
        m_virements->supprimer(id);
    } catch (const CashfloodException &exception) {
        QMessageBox::warning(this, tr("Annulation impossible"), QString::fromStdString(exception.what()));
    }
    rafraichir();
}
