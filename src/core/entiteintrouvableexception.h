#ifndef ENTITEINTROUVABLEEXCEPTION_H
#define ENTITEINTROUVABLEEXCEPTION_H
#include "cashfloodexception.h"
#include <QObject>
/**
 * @brief EntiteIntrouvableException classe fille de CashfloodException
 * décrivant les erreurs concernant l'inexistence d'une entité
 */
class EntiteIntrouvableException final: public CashfloodException{
public:
    /**
     * @brief Le constructeur de la classe qui compse le
     * message décrivant l'erreur liée à l'inexistence d'une classe.
     * L'exception doit être lancée lorsqu'une recherche par identifiant ne
     * donne pas de résultat
     * @param entite donnant le nom du type d'entité auquel est lié le message
     * @param id donnant l'identifiant de l'entité
     */
    EntiteIntrouvableException(const QString &entite, int id):
        CashfloodException(QObject::tr("Aucun élément de type %1 avec "
                                       "l'identifiant %2").arg(entite).arg(id)){}
    /**
     * @brief EntiteIntrouvableException constructeur secondaire de la classe qui compose le
     * message décrivant l'erreur liée à l'inexistence d'une classe.
     * @param message le message à afficher lors de l'erreur
     */
    explicit EntiteIntrouvableException(const QString &message):CashfloodException(message){}
};

#endif // ENTITEINTROUVABLEEXCEPTION_H
