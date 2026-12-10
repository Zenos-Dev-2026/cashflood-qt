#ifndef PAGEPARAMETRES_H
#define PAGEPARAMETRES_H

#include "ui/pagebase.h"

/**
 * @brief Page Parametres : reinitialisation de toutes les donnees.
 *
 * La reinitialisation vide la base puis remet les categories par defaut
 * (DatabaseManager::reinitialiserDonnees). Elle demande deux confirmations,
 * puis emet donneesReinitialisees() pour que MainWindow rafraichisse les pages.
 */
class PageParametres final : public PageBase
{
    Q_OBJECT

public:
    explicit PageParametres(QWidget *parent = nullptr);

    void rafraichir() override;
    QString titre() const override;

signals:
    /** @brief Emis apres une reinitialisation reussie. */
    void donneesReinitialisees();

private slots:
    void reinitialiser();
};

#endif // PAGEPARAMETRES_H
