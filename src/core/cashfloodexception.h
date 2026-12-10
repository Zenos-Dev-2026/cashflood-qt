#ifndef CASHFLOODEXCEPTION_H
#define CASHFLOODEXCEPTION_H
#include <stdexcept>
#include <QString>
/** @brief Classe mère de toutes les exception d'application.
 *  Utilisée comme structure de base pour la récupération de divers types de messages d'erreurs
 */
class CashfloodException :public std::runtime_error{
public:
    /** @brief Le constructeur de la classe qui récupère un
     * message décrivant l'erreur et le mémorise.
     * @param message est le texte décrivant l'erreur devant être affichée
     * à l'utilisateur
     */
    explicit CashfloodException(const QString &message): std::runtime_error(message.toStdString()){}
};

#endif // CASHFLOODEXCEPTION_H
