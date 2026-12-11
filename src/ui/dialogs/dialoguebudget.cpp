#include "dialoguebudget.h"

#include <QFormLayout>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QVBoxLayout>

/** @brief Construit le formulaire et coche les categories deja couvertes. */
DialogueBudget::DialogueBudget(const Budget &budget,
                               const QVector<std::shared_ptr<Categorie> > &categories,
                               QWidget *parent)
    : DialogueBase(parent),
      m_nom(new QLineEdit(this)),
      m_plafond(new QSpinBox(this)),
      m_periode(new QComboBox(this)),
      m_dateDebut(new QDateEdit(this)),
      m_categories(new QListWidget(this)),
      m_id(budget.id())
{
    setWindowTitle(budget.estPersistee() ? tr("Modifier le budget") : tr("Nouveau budget"));

    m_nom->setText(budget.nom());
    m_nom->setMaxLength(60);

    m_plafond->setRange(1, 2000000000);
    m_plafond->setValue(static_cast<int>(qMin<qint64>(qMax<qint64>(budget.plafond(), 1), 2000000000)));

    m_periode->addItem(Budget::periodeVersTexte(Periode::Hebdomadaire),
                       static_cast<int>(Periode::Hebdomadaire));
    m_periode->addItem(Budget::periodeVersTexte(Periode::Mensuelle),
                       static_cast<int>(Periode::Mensuelle));
    m_periode->addItem(Budget::periodeVersTexte(Periode::Annuelle),
                       static_cast<int>(Periode::Annuelle));
    m_periode->setCurrentIndex(static_cast<int>(budget.periode()));

    m_dateDebut->setCalendarPopup(true);
    m_dateDebut->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_dateDebut->setDate(budget.dateDebut().isValid() ? budget.dateDebut() : QDate::currentDate());

    for (const std::shared_ptr<Categorie> &categorie : categories) {
        if (!categorie) {
            continue;
        }
        auto *item = new QListWidgetItem(categorie->description(), m_categories);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(budget.couvre(categorie->id()) ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, categorie->id());
    }

    auto *formulaire = new QFormLayout();
    formulaire->addRow(tr("Nom :"), m_nom);
    formulaire->addRow(tr("Plafond :"), m_plafond);
    formulaire->addRow(tr("Période :"), m_periode);
    formulaire->addRow(tr("Date de début :"), m_dateDebut);
    formulaire->addRow(tr("Catégories :"), m_categories);

    m_contenu->addLayout(formulaire);

    m_nom->setFocus();
}

Budget DialogueBudget::budget() const
{
    Budget valeur(m_id,
                  m_nom->text(),
                  static_cast<qint64>(m_plafond->value()),
                  static_cast<Periode>(m_periode->currentData().toInt()),
                  m_dateDebut->date());

    QSet<int> ids;
    for (int i = 0; i < m_categories->count(); ++i) {
        const QListWidgetItem *item = m_categories->item(i);
        if (item && item->checkState() == Qt::Checked) {
            ids.insert(item->data(Qt::UserRole).toInt());
        }
    }
    valeur.setCategorieIds(ids);
    return valeur;
}

bool DialogueBudget::valider()
{
    const Budget valeur = budget();
    QString erreur;
    if (!valeur.estValide(&erreur)) {
        QMessageBox::warning(this, tr("Saisie invalide"), erreur);
        return false;
    }
    return true;
}
