#ifndef COMPTESERVICE_H
#define COMPTESERVICE_H

#include "data/irepository.h"
#include "models/compte.h"

#include <QString>
#include <QVector>

/**
 * @brief Regles metier autour des comptes.
 *
 * Le service ignore ou les comptes sont stockes : il ne connait
 * que le contrat IRepository.
 */
class CompteService
{
public:
    /**
     * @brief Construit le service sur un depot existant.
     * @param depot Depot a utiliser, non nul. Le service ne le possede
     *              pas : il doit vivre plus longtemps que le service.
     */
    explicit CompteService(IRepository<Compte> *depot);

    /** @brief Tous les comptes, tries par position d'affichage. */
    QVector<ComptePtr> comptes() const;

    /** @brief Le compte d'identifiant donne, ou nullptr s'il n'existe pas. */
    ComptePtr compte(int id) const;

    /**
     * @brief Cree un compte et l'enregistre.
     * @param nom Nom du compte, nettoye des espaces superflus.
     * @param type Type du compte.
     * @param soldeInitial Solde de depart en FCFA.
     * @param erreur Message d'erreur si le compte est refuse.
     * @return true si le compte a ete cree et enregistre.
     */
    bool ajouter(const QString &nom,
                 TypeCompte type,
                 qint64 soldeInitial,
                 QString *erreur = nullptr);

    /**
     * @brief Enregistre les modifications d'un compte deja stocke.
     * @param compte Compte modifie, non nul.
     * @param erreur Message d'erreur si le compte est refuse.
     * @return true si l'enregistrement a reussi.
     */
    bool modifier(const ComptePtr &compte, QString *erreur = nullptr);

    /**
     * @brief Supprime un compte.
     * @note Ne touche pas aux transactions : leur sort est decide
     *       par TransactionService.
     * @return true si le compte existait.
     */
    bool supprimer(int id);

    /** @brief Monte le compte d'un rang dans l'ordre d'affichage. */
    bool monter(int id);

    /** @brief Descend le compte d'un rang dans l'ordre d'affichage. */
    bool descendre(int id);

private:
    /** @brief Position libre a la fin de la liste. */
    int prochainePosition() const;

    /** @brief Deplace un compte de sens rangs puis reindexe la liste. */
    bool deplacer(int id, int sens);

    IRepository<Compte> *m_depot;
};

#endif // COMPTESERVICE_H
