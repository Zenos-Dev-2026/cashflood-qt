#ifndef BASEDEDONNEESEXCEPTION_H
#define BASEDEDONNEESEXCEPTION_H
#include "cashfloodexception.h"
#include <QObject>
/**
 * @brief BaseDeDonneesException classe fille de CashfloodException servant à la composition des messages
 * d'erreur dans les cas d'erreur dans l'usage de la base de données
 */
class BaseDeDonneesException final: public CashfloodException{
public:
    /**
     * @brief constructeur composant le message d'erreur lié à l'utilisation de
     * la base de données
     * @param contexte Décrit le contexte
     * @param detail Donne le détail de l'erreur en question
     */
    BaseDeDonneesException(const QString &contexte, const QString &detail):
        CashfloodException(QObject::tr("Une erreur est survenue lors de: %1."
                                       " Détail: %2").arg(contexte,detail)){}
};

#endif // BASEDEDONNEESEXCEPTION_H
