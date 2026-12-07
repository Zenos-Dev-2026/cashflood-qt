#ifndef PANNEAURECHERCHE_H
#define PANNEAURECHERCHE_H

#include "filtretransaction.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QLineEdit>
#include <QPair>
#include <QVector>
#include <QWidget>

/**
 * @brief Panneau de filtres : dates, compte, categorie, type, montants et texte.
 * Il ne contient aucune regle metier : il construit un FiltreTransaction et emet un signal.
 */
class PanneauRecherche final : public QWidget
{
    Q_OBJECT

public:
    /** @brief Construit les champs de recherche et connecte leurs signaux. */
    explicit PanneauRecherche(QWidget *parent = nullptr);

    /** @brief Filtre courant, pret a etre envoye au CategorieService. */
    FiltreTransaction filtre() const;

    /** @brief Remplit la liste des comptes (identifiant, libelle). */
    void setComptes(const QVector<QPair<int, QString> > &comptes);

    /** @brief Remplit la liste des categories (identifiant, libelle). */
    void setCategories(const QVector<QPair<int, QString> > &categories);

public slots:
    /** @brief Desactive tous les criteres et emet un filtre vide. */
    void effacer();

signals:
    /** @brief Emis a chaque modification des criteres de recherche. */
    void filtreChanged(const FiltreTransaction &filtre);

private slots:
    /** @brief Reconstruit le filtre courant et l'emet. */
    void emettreFiltre();

private:
    QDateEdit *m_dateDebut;
    QDateEdit *m_dateFin;
    QComboBox *m_compte;
    QComboBox *m_categorie;
    QComboBox *m_type;
    QLineEdit *m_montantMin;
    QLineEdit *m_montantMax;
    QLineEdit *m_texte;
    QCheckBox *m_actif;
};

#endif // PANNEAURECHERCHE_H
