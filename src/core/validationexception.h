#ifndef VALIDATIONEXCEPTION_H
#define VALIDATIONEXCEPTION_H
#include "cashfloodexception.h"
/**
 * @brief ValidationException est une classe fille de CashfloodException
 * donnant les messages d'erreur liés à la validation des entités
 */
class ValidationException final: public CashfloodException{
public:
    /** @brief Le constructeur de la classe qui récupère un
     * message décrivant l'erreur et le mémorise.
     * @param message est le texte décrivant l'erreur devant être affichée
     * à l'utilisateur. Ce message est fourni par l'entité l'appelant.
     */
    explicit ValidationException(const QString &message):CashfloodException(message){}
};

#endif // VALIDATIONEXCEPTION_H
