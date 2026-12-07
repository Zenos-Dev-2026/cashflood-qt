#ifndef PAGEBASE_H
#define PAGEBASE_H

#include <QString>
#include <QWidget>

/**
 * @brief Contrat commun a toutes les pages de l'application.
 *
 * MainWindow ne connait que PageBase : il peut rafraichir n'importe
 * quelle page sans savoir laquelle. C'est le polymorphisme applique
 * a l'interface.
 */
class PageBase : public QWidget
{
public:
    /** @brief Construit la page. @param parent Widget parent, ou nullptr. */
    explicit PageBase(QWidget *parent = nullptr)
        : QWidget(parent)
    {
    }

    /** @brief Recharge les donnees affichees depuis les services. */
    virtual void rafraichir() = 0;

    /** @brief Titre de la page, affiche dans la navigation. */
    virtual QString titre() const = 0;
};

#endif // PAGEBASE_H
