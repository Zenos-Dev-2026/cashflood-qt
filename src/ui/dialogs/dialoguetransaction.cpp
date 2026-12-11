#include "ui/dialogs/dialoguetransaction.h"

#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>

DialogueTransaction::DialogueTransaction(const QVector<ComptePtr> &comptes,
                                         QWidget *parent)
    : DialogueBase(parent)
    , m_type(new QComboBox(this))
    , m_compte(new QComboBox(this))
    , m_categorie(new QComboBox(this))
    , m_montant(new QSpinBox(this))
    , m_date(new QDateEdit(QDate::currentDate(), this))
    , m_libelle(new QLineEdit(this))
{
    setWindowTitle(tr("Nouvelle transaction"));

    m_type->addItem(tr("Revenu"), static_cast<int>(TypeTransaction::Revenu));
    m_type->addItem(tr("Dépense"), static_cast<int>(TypeTransaction::Depense));

    for (const ComptePtr &compte : comptes) {
        if (compte) {
            m_compte->addItem(compte->nom(), compte->id());
        }
    }

    // Les categories sont fournies par definirCategories() (service de C) ;
    // la liste suit le type choisi.
    connect(m_type, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) { remplirCategories(); });

    m_montant->setRange(0, 2000000000);
    m_montant->setSingleStep(500);
    m_montant->setSuffix(tr(" FCFA"));

    m_date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_date->setCalendarPopup(true);

    QFormLayout *formulaire = new QFormLayout;
    formulaire->addRow(tr("Type"), m_type);
    formulaire->addRow(tr("Compte"), m_compte);
    formulaire->addRow(tr("Catégorie"), m_categorie);
    formulaire->addRow(tr("Montant"), m_montant);
    formulaire->addRow(tr("Date"), m_date);
    formulaire->addRow(tr("Libelle"), m_libelle);

    m_contenu->addLayout(formulaire);

    resize(420, 240);
}

void DialogueTransaction::definirCategories(const QVector<std::shared_ptr<Categorie>> &categories)
{
    m_categories = categories;
    remplirCategories();
}

void DialogueTransaction::remplirCategories()
{
    const int selection = m_categorie->currentData().toInt();
    const NatureCategorie nature = (type() == TypeTransaction::Revenu)
            ? NatureCategorie::Revenu : NatureCategorie::Depense;

    m_categorie->clear();
    for (const std::shared_ptr<Categorie> &categorie : m_categories) {
        if (categorie && categorie->nature() == nature) {
            m_categorie->addItem(categorie->nom(), categorie->id());
        }
    }

    const int index = m_categorie->findData(selection);
    if (index >= 0) {
        m_categorie->setCurrentIndex(index);
    }
}

void DialogueTransaction::charger(const TransactionPtr &transaction)
{
    if (!transaction) {
        return;
    }

    setWindowTitle(tr("Modifier la transaction"));

    m_type->setCurrentIndex(m_type->findData(static_cast<int>(transaction->type())));
    m_type->setEnabled(false);   // le type ne change pas : Revenu ou Depense

    m_compte->setCurrentIndex(m_compte->findData(transaction->compteId()));
    m_categorie->setCurrentIndex(m_categorie->findData(transaction->categorieId()));
    m_montant->setValue(static_cast<int>(transaction->montant()));
    m_date->setDate(transaction->date());
    m_libelle->setText(transaction->libelle());
}

TypeTransaction DialogueTransaction::type() const
{
    return static_cast<TypeTransaction>(m_type->currentData().toInt());
}

int DialogueTransaction::compteId() const
{
    return m_compte->currentData().toInt();
}

int DialogueTransaction::categorieId() const
{
    return m_categorie->currentData().toInt();
}

qint64 DialogueTransaction::montant() const
{
    return static_cast<qint64>(m_montant->value());
}

QDate DialogueTransaction::date() const
{
    return m_date->date();
}

QString DialogueTransaction::libelle() const
{
    return m_libelle->text().trimmed();
}

bool DialogueTransaction::valider()
{
    if (m_compte->currentIndex() < 0) {
        QMessageBox::warning(this,
                             tr("Compte manquant"),
                             tr("Ajoutez d'abord un compte avant de saisir une transaction."));
        return false;
    }

    if (m_categorie->currentIndex() < 0) {
        QMessageBox::warning(this,
                             tr("Catégorie manquante"),
                             tr("Aucune catégorie ne correspond à ce type : créez-en une dans la page Catégories."));
        return false;
    }

    if (m_montant->value() <= 0) {
        QMessageBox::warning(this,
                             tr("Montant invalide"),
                             tr("Le montant doit etre superieur a zero."));
        m_montant->setFocus();
        return false;
    }

    if (m_libelle->text().trimmed().isEmpty()) {
        QMessageBox::warning(this,
                             tr("Libelle manquant"),
                             tr("Le libelle de la transaction ne peut pas etre vide."));
        m_libelle->setFocus();
        return false;
    }

    return true;
}
