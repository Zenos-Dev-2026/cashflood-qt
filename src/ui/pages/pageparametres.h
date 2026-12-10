#ifndef PAGEPARAMETRES_H
#define PAGEPARAMETRES_H

#include "ui/pagebase.h"

class QComboBox;

/**
 * @brief Page Parametres : apparence (theme) et reinitialisation des donnees.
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
    /** @brief Applique le theme choisi dans la liste (Clair ou Sombre). */
    void changerTheme(int index);

private:
    QComboBox *m_theme;
};

#endif // PAGEPARAMETRES_H
