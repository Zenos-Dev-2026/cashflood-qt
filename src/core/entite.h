#ifndef ENTITE_H
#define ENTITE_H
#include <QString>
#include <memory>
/** @brief Classe abstraite montrant la structure de toutes les entités
 *
 * Elle hérite de std::enable_shared_from_this pour qu'un dépôt puisse
 * retrouver le pointeur partagé qui possède déjà l'entité (RepositoryMemoire),
 * au lieu d'en fabriquer un second qui la détruirait deux fois.
 */
class Entite : public std::enable_shared_from_this<Entite>
{
private:
    int m_id;
public:
    /** @brief Destructeur virtuel
     * permettant la destruction correcte d'un objet de type Entite
     * via un pointeur vers Entite
     */
    virtual ~Entite() = default;

    /**
     * @brief id permet de retourner l'identifiant
     * de l'entité
     * @return L'identifiant de l'entité
     */
    int id() const {return m_id;}

    /**
     * @brief setId permet d'établir l'identifiant de l'entité lorsqu'elle est enregistrée
     * @param id Identifiant d'une entité
    */
    void setId(int id){m_id=id;}

    /**
     * @brief estPersistee Permet de vérifier si l'entité est enregistré
     * @return Si l'entité est enregistrée ou non
    */
    bool estPersistee() const {return m_id>0;}

    /**
     * @brief estValide Méthode abstraite vérifiant la validité de chaque entité
     * @param erreur servant à récupérer un message d'erreur
     * donnant la raison du refus si erreur n'est pas nul
     * sinon ne renvoie rien
     * @return Si l'entité est valide ou non
     */
    virtual bool estValide(QString *erreur = nullptr) const = 0;

    /**
     * @brief description Méthode abstraite faisant la description de chaque entité
     * @return Un texte décrivant l'entité
     */
    virtual QString description() const = 0;
protected:

    /** @brief Constructeur initialisant l'identifiant à zéro
     *  @param id est l'identifiant propre de chaque entité.
     *  Un identifiant à 0 signifie que l'entité n'est pas encore enregistrée
    */
    explicit Entite(int id = 0): m_id(id){}
};

#endif // ENTITE_H
