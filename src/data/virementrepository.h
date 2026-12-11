#ifndef VIREMENTREPOSITORY_H
#define VIREMENTREPOSITORY_H

#include "data/sqlrepository.h"
#include "models/virement.h"

/**
 * @brief Acces SQL aux virements (table « virements »), creee a la demande
 * comme celle des recurrences. Supprimer un compte supprime ses virements.
 */
class VirementRepository final : public SqlRepository<Virement>
{
public:
    QVector<std::shared_ptr<Virement>> trouverTous() const override;
    std::shared_ptr<Virement> trouverParId(int id) const override;
    void sauvegarder(Virement &entite) override;
    void supprimer(int id) override;

private:
    void assurerTable() const;

    QString nomTable() const override;
    QStringList colonnes() const override;
    void lierValeurs(QSqlQuery &requete, const Virement &entite) const override;
    std::shared_ptr<Virement> versEntite(const QSqlRecord &ligne) const override;
    QString nomEntite() const override;
};

#endif // VIREMENTREPOSITORY_H
