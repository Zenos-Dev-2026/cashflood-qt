#ifndef PAGEOBJECTIFS_H
#define PAGEOBJECTIFS_H

#include "ui/pagebase.h"

class CompteService;
class ObjectifService;
class QGridLayout;
class QLabel;
class QPushButton;
class QScrollArea;

/** @brief Page « Objectifs » : une carte par objectif d'epargne, avec sa progression. */
class PageObjectifs final : public PageBase
{
    Q_OBJECT

public:
    PageObjectifs(ObjectifService *objectifs, CompteService *comptes, QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

private slots:
    void ajouter();
    void modifier(int id);
    void supprimer(int id);

private:
    void viderGrille();

    ObjectifService *m_objectifs;
    CompteService *m_comptes;
    QPushButton *m_boutonAjouter;
    QLabel *m_resume;
    QLabel *m_vide;
    QGridLayout *m_grille;
    QScrollArea *m_defilement;
};

#endif // PAGEOBJECTIFS_H
