#ifndef APPLICATIONCASHFLOOD_H
#define APPLICATIONCASHFLOOD_H

#include <QApplication>

/**
 * @brief Application Qt munie d'un filet de securite.
 *
 * Une exception qui sortirait d'un slot (erreur SQL inattendue, entite
 * introuvable...) fermerait brutalement le programme. notify() l'intercepte,
 * l'affiche dans une boite de dialogue et laisse l'application continuer.
 * Les pages doivent tout de meme traiter leurs erreurs prevues : ce filet
 * ne sert qu'aux cas imprevus.
 */
class ApplicationCashflood final : public QApplication
{
public:
    ApplicationCashflood(int &argc, char **argv);

    /** @brief Distribue l'evenement et intercepte toute exception non traitee. */
    bool notify(QObject *destinataire, QEvent *evenement) override;
};

#endif // APPLICATIONCASHFLOOD_H
