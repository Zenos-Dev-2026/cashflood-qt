#ifndef OBJECTIFREPOSITORY_H
#define OBJECTIFREPOSITORY_H

#include "data/sqlrepository.h"
#include "models/objectifepargne.h"

/**
 * @brief Acces SQL aux objectifs d'epargne (table « objectifs »), creee a la
 * demande. Supprimer le compte supprime ses objectifs.
 */
class ObjectifRepository final : public SqlRepository<ObjectifEpargne>
{
public:
    QVector<std::shared_ptr<ObjectifEpargne>> trouverTous() const override;
    std::shared_ptr<ObjectifEpargne> trouverParId(int id) const override;
    void sauvegarder(ObjectifEpargne &entite) override;
    void supprimer(int id) override;

private:
    void assurerTable() const;

    QString nomTable() const override;
    QStringList colonnes() const override;
    void lierValeurs(QSqlQuery &requete, const ObjectifEpargne &entite) const override;
    std::shared_ptr<ObjectifEpargne> versEntite(const QSqlRecord &ligne) const override;
    QString nomEntite() const override;
};

#endif // OBJECTIFREPOSITORY_H
