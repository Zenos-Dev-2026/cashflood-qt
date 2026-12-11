#include "ui/dialogs/dialoguerecurrence.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QSpinBox>

DialogueRecurrence::DialogueRecurrence(const QVector<ComptePtr> &comptes,
                                       const QVector<std::shared_ptr<Categorie>> &categories,
                                       QWidget *parent)
    : DialogueBase(parent),
      m_categories(categories),
      m_type(new QComboBox(this)),
      m_libelle(new QLineEdit(this)),
      m_montant(new QSpinBox(this)),
      m_compte(new QComboBox(this)),
      m_categorie(new QComboBox(this)),
      m_frequence(new QComboBox(this)),
      m_debut(new QDateEdit(QDate::currentDate(), this)),
      m_avecFin(new QCheckBox(tr("Jusqu'au"), this)),
      m_fin(new QDateEdit(QDate::currentDate().addYears(1), this)),
      m_apercu(new QLabel(this))
{
    setWindowTitle(tr("Nouvelle opération récurrente"));

    m_type->addItem(tr("Dépense"), static_cast<int>(TypeTransaction::Depense));
    m_type->addItem(tr("Revenu"), static_cast<int>(TypeTransaction::Revenu));
    m_libelle->setPlaceholderText(tr("Loyer, salaire, abonnement, tontine…"));
    m_montant->setRange(0, 2000000000);
    m_montant->setSingleStep(500);
    m_montant->setSuffix(tr(" FCFA"));
    for (const ComptePtr &compte : comptes) {
        if (compte) {
            m_compte->addItem(compte->nom(), compte->id());
        }
    }
    for (Frequence valeur : {Frequence::Quotidienne, Frequence::Hebdomadaire,
                             Frequence::Mensuelle, Frequence::Annuelle}) {
        m_frequence->addItem(Recurrence::nomFrequence(valeur), static_cast<int>(valeur));
    }
    m_frequence->setCurrentIndex(m_frequence->findData(static_cast<int>(Frequence::Mensuelle)));

    for (QDateEdit *date : {m_debut, m_fin}) {
        date->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        date->setCalendarPopup(true);
    }
    m_fin->setEnabled(false);
    m_apercu->setWordWrap(true);
    m_apercu->setObjectName(QStringLiteral("detailIndicateur"));

    auto *ligneFin = new QHBoxLayout();
    ligneFin->addWidget(m_avecFin);
    ligneFin->addWidget(m_fin, 1);

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Type"), m_type);
    formulaire->addRow(tr("Libellé"), m_libelle);
    formulaire->addRow(tr("Montant"), m_montant);
    formulaire->addRow(tr("Compte"), m_compte);
    formulaire->addRow(tr("Catégorie"), m_categorie);
    formulaire->addRow(tr("Fréquence"), m_frequence);
    formulaire->addRow(tr("À partir du"), m_debut);
    formulaire->addRow(tr("Fin"), ligneFin);
    m_contenu->addLayout(formulaire);
    m_contenu->addWidget(m_apercu);

    const auto rafraichirApercu = [this] { mettreAJourApercu(); };
    connect(m_type, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, [this](int) {
                remplirCategories();
                mettreAJourApercu();
            });
    connect(m_frequence, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this, rafraichirApercu);
    connect(m_debut, &QDateEdit::dateChanged, this, rafraichirApercu);
    connect(m_fin, &QDateEdit::dateChanged, this, rafraichirApercu);
    connect(m_avecFin, &QCheckBox::toggled, this, [this](bool coche) {
        m_fin->setEnabled(coche);
        mettreAJourApercu();
    });

    remplirCategories();
    mettreAJourApercu();
    resize(440, 360);
}

void DialogueRecurrence::charger(const RecurrencePtr &recurrence)
{
    if (!recurrence) {
        return;
    }
    setWindowTitle(tr("Modifier l'opération récurrente"));
    m_dejaGenerees = recurrence->nombreGenerees();

    m_type->setCurrentIndex(m_type->findData(static_cast<int>(recurrence->type())));
    m_type->setEnabled(false);   // comme pour une transaction : le type ne change pas
    m_libelle->setText(recurrence->libelle());
    m_montant->setValue(static_cast<int>(recurrence->montant()));
    m_compte->setCurrentIndex(m_compte->findData(recurrence->compteId()));
    remplirCategories();
    m_categorie->setCurrentIndex(m_categorie->findData(recurrence->categorieId()));
    m_frequence->setCurrentIndex(m_frequence->findData(static_cast<int>(recurrence->frequence())));
    m_debut->setDate(recurrence->dateDebut());
    // Les echeances deja creees sont calculees depuis la date de debut : on la fige.
    m_debut->setEnabled(m_dejaGenerees == 0);
    m_frequence->setEnabled(m_dejaGenerees == 0);
    m_avecFin->setChecked(recurrence->dateFin().isValid());
    if (recurrence->dateFin().isValid()) {
        m_fin->setDate(recurrence->dateFin());
    }
    mettreAJourApercu();
}

Recurrence DialogueRecurrence::recurrence(int id, int nombreGenerees, bool active) const
{
    return Recurrence(id, m_compte->currentData().toInt(), m_categorie->currentData().toInt(),
                      type(), static_cast<qint64>(m_montant->value()), m_libelle->text(),
                      frequence(), m_debut->date(),
                      m_avecFin->isChecked() ? m_fin->date() : QDate(), nombreGenerees, active);
}

TypeTransaction DialogueRecurrence::type() const
{
    return static_cast<TypeTransaction>(m_type->currentData().toInt());
}

Frequence DialogueRecurrence::frequence() const
{
    return Recurrence::frequenceDepuisInt(m_frequence->currentData().toInt());
}

void DialogueRecurrence::remplirCategories()
{
    const int selection = m_categorie->currentData().toInt();
    const NatureCategorie nature = type() == TypeTransaction::Revenu ? NatureCategorie::Revenu
                                                                     : NatureCategorie::Depense;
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

void DialogueRecurrence::mettreAJourApercu()
{
    const Recurrence apercu = recurrence(0, m_dejaGenerees);
    const QDate prochaine = apercu.prochaineEcheance();
    if (!prochaine.isValid()) {
        m_apercu->setText(tr("Aucune échéance à venir : la date de fin est déjà passée."));
        return;
    }
    const QLocale francais(QLocale::French);
    QString texte = tr("Prochaine échéance : %1.")
                        .arg(francais.toString(prochaine, QStringLiteral("dddd d MMMM yyyy")));
    const int rattrapage = apercu.echeancesDues(QDate::currentDate()).size();
    if (rattrapage > 0) {
        texte += QLatin1Char(' ')
                 + (rattrapage == 1
                        ? tr("1 opération déjà échue sera ajoutée dès la validation.")
                        : tr("%1 opérations déjà échues seront ajoutées dès la validation.")
                              .arg(rattrapage));
    }
    m_apercu->setText(texte);
}

bool DialogueRecurrence::valider()
{
    if (m_compte->currentIndex() < 0) {
        QMessageBox::warning(this, tr("Compte manquant"),
                             tr("Ajoutez d'abord un compte dans la page Comptes."));
        return false;
    }
    if (m_categorie->currentIndex() < 0) {
        QMessageBox::warning(this, tr("Catégorie manquante"),
                             tr("Aucune catégorie ne correspond à ce type : créez-en une "
                                "dans la page Catégories."));
        return false;
    }
    QString erreur;
    if (!recurrence(0, m_dejaGenerees).estValide(&erreur)) {
        QMessageBox::warning(this, tr("Opération récurrente invalide"), erreur);
        return false;
    }
    const int rattrapage = recurrence(0, m_dejaGenerees).echeancesDues(QDate::currentDate()).size();
    if (rattrapage > 12) {
        const auto reponse = QMessageBox::question(
            this, tr("Beaucoup d'échéances passées"),
            tr("%1 opérations passées vont être créées d'un coup. Continuer ?").arg(rattrapage),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        return reponse == QMessageBox::Yes;
    }
    return true;
}
