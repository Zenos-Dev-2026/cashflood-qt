#ifndef CATEGORIESERVICE_H
#define CATEGORIESERVICE_H

#include "categorie.h"
#include "filtretransaction.h"
#include "irepository.h"
#include "transaction.h"

#include <QObject>
#include <QVector>

#include <memory>

/**
 * @brief Service de la couche metier pour les categories et la recherche.
 * Recoit ses repositories par injection dans le constructeur (Facade).
 * Aucun SQL et aucun widget : seulement des regles metier et un signal.
 */
class CategorieService final : public QObject
{
    Q_OBJECT

public:
    /** @brief Injecte les depots de categories et de transactions. */
    explicit CategorieService(IRepository<Categorie> *depotCategories,
                              IRepository<Transaction> *depotTransactions,
                              QObject *parent = nullptr);

    /** @brief Toutes les categories persistees. */
    QVector<std::shared_ptr<Categorie> > categories() const;

    /** @brief Categorie d'identifiant donne ; leve une exception si absente. */
    std::shared_ptr<Categorie> categorie(int id) const;

    /** @brief Valide, controle l'unicite puis persiste une nouvelle categorie. */
    void ajouter(Categorie &categorie);

    /** @brief Valide, controle l'unicite puis met a jour une categorie existante. */
    void modifier(Categorie &categorie);

    /** @brief Supprime une categorie, apres reaffectation eventuelle de ses transactions. */
    void supprimer(int id, int idRemplacement = 0);

    /** @brief Nombre de transactions utilisant la categorie. */
    bool estUtilisee(int categorieId, int *nombre = nullptr) const;

    /** @brief Reaffecte les transactions d'une categorie vers une autre. */
    void reaffecter(int categorieSource, int categorieCible);

    /** @brief Recherche en memoire ; le repository peut optimiser avec le filtre. */
    QVector<std::shared_ptr<Transaction> > transactions(const FiltreTransaction &filtre) const;

signals:
    /** @brief Emis apres toute modification persistante des donnees. */
    void donneesModifiees();

private:
    /** @brief Refuse un doublon (meme nom, meme nature). */
    void verifierUnicite(const Categorie &categorie) const;

    IRepository<Categorie> *m_depotCategories;
    IRepository<Transaction> *m_depotTransactions;
};

#endif // CATEGORIESERVICE_H
