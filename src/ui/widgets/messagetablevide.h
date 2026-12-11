#ifndef MESSAGETABLEVIDE_H
#define MESSAGETABLEVIDE_H

#include <QObject>
#include <QString>

class QAbstractItemView;

/**
 * @brief Etat vide d'un tableau : quand il n'a aucune ligne, un message centre
 * explique comment le remplir, sous les en-tetes de colonnes qui restent visibles.
 *
 * Filtre d'evenements pose sur la zone d'affichage du tableau : la page n'a ni
 * widget a cacher ni disposition a modifier.
 */
class MessageTableVide : public QObject
{
public:
    /** @brief Installe le message sur une vue (une seule fois par vue). */
    static void installer(QAbstractItemView *vue, const QString &message);
    /** @brief Change le message (par exemple « aucun resultat » quand un filtre est actif). */
    static void definirMessage(QAbstractItemView *vue, const QString &message);

protected:
    bool eventFilter(QObject *objet, QEvent *evenement) override;

private:
    explicit MessageTableVide(QAbstractItemView *vue);

    QAbstractItemView *m_vue;
    bool m_enCours = false;
};

#endif // MESSAGETABLEVIDE_H
