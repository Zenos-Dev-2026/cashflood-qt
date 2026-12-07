#ifndef PAGECATEGORIES_H
#define PAGECATEGORIES_H

#include "categorieservice.h"
#include "pagebase.h"

#include <QTableWidget>

/** @brief Page de gestion des categories : ajout, modification, suppression. */
class PageCategories final : public PageBase
{
    Q_OBJECT

public:
    /** @brief Construit la page et injecte le service des categories. */
    explicit PageCategories(CategorieService *service, QWidget *parent = nullptr);

    /** @brief Titre affiche dans la navigation. */
    QString titre() const override;

    /** @brief Recharge le tableau depuis le service. */
    void rafraichir() override;

private slots:
    /** @brief Ouvre le dialogue de creation d'une categorie. */
    void ajouter();

    /** @brief Ouvre le dialogue de modification de la categorie selectionnee. */
    void modifier();

    /** @brief Supprime la categorie selectionnee, avec reaffectation si necessaire. */
    void supprimer();

private:
    /** @brief Identifiant de la categorie selectionnee, ou 0. */
    int categorieSelectionnee() const;

    CategorieService *m_service;
    QTableWidget *m_tableau;
};

#endif // PAGECATEGORIES_H
