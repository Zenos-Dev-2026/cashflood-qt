#include "ui/dialogs/dialoguevirement.h"

#include "core/cashfloodexception.h"
#include "services/transactionservice.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QSpinBox>

DialogueVirement::DialogueVirement(const QVector<ComptePtr> &comptes,
                                   const TransactionService *transactions, QWidget *parent)
    : DialogueBase(parent),
      m_transactions(transactions),
      m_source(new QComboBox(this)),
      m_destination(new QComboBox(this)),
      m_montant(new QSpinBox(this)),
      m_date(new QDateEdit(QDate::currentDate(), this)),
      m_libelle(new QLineEdit(this)),
      m_solde(new QLabel(this))
{
    setWindowTitle(tr("Nouveau virement"));
    for (const ComptePtr &compte : comptes) {
        if (compte) {
            m_source->addItem(compte->nom(), compte->id());
            m_destination->addItem(compte->nom(), compte->id());
        }
    }
    if (m_destination->count() > 1) {
        m_destination->setCurrentIndex(1);
    }
    m_montant->setRange(0, 2000000000);
    m_montant->setSingleStep(1000);
    m_montant->setSuffix(tr(" FCFA"));
    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_date->setCalendarPopup(true);
    m_libelle->setPlaceholderText(tr("Retrait, mise en épargne… (facultatif)"));
    m_solde->setObjectName(QStringLiteral("detailIndicateur"));

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Depuis"), m_source);
    formulaire->addRow(QString(), m_solde);
    formulaire->addRow(tr("Vers"), m_destination);
    formulaire->addRow(tr("Montant"), m_montant);
    formulaire->addRow(tr("Date"), m_date);
    formulaire->addRow(tr("Libellé"), m_libelle);
    m_contenu->addLayout(formulaire);

    connect(m_source, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { mettreAJourSolde(); });
    mettreAJourSolde();
    resize(400, 260);
}

Virement DialogueVirement::virement() const
{
    return Virement(0, m_source->currentData().toInt(), m_destination->currentData().toInt(),
                    static_cast<qint64>(m_montant->value()), m_date->date(), m_libelle->text());
}

qint64 DialogueVirement::soldeSource() const
{
    // Appele depuis des slots (changement de compte, validation) : aucune exception ne sort.
    try {
        return m_transactions ? m_transactions->solde(m_source->currentData().toInt()) : 0;
    } catch (const CashfloodException &) {
        return 0;
    }
}

void DialogueVirement::mettreAJourSolde()
{
    m_solde->setText(tr("Solde disponible : %1 FCFA")
                         .arg(QLocale(QLocale::French).toString(soldeSource())));
}

bool DialogueVirement::valider()
{
    if (m_source->count() < 2) {
        QMessageBox::warning(this, tr("Virement impossible"),
                             tr("Il faut au moins deux comptes pour faire un virement."));
        return false;
    }
    QString erreur;
    if (!virement().estValide(&erreur)) {
        QMessageBox::warning(this, tr("Virement invalide"), erreur);
        return false;
    }
    if (m_montant->value() > soldeSource()) {
        const auto reponse = QMessageBox::question(
            this, tr("Solde insuffisant"),
            tr("Le compte « %1 » passera en négatif. Faire le virement quand même ?")
                .arg(m_source->currentText()),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        return reponse == QMessageBox::Yes;
    }
    return true;
}
