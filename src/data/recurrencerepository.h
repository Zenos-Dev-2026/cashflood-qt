#ifndef RECURRENCEREPOSITORY_H
#define RECURRENCEREPOSITORY_H

#include "data/sqlrepository.h"
#include "models/recurrence.h"

/**
 * @brief Acces SQL aux operations recurrentes (table « recurrences »).
 *
 * La table a ete ajoutee apres la version 2 du schema : le repository la cree
 * lui-meme si elle manque (CREATE TABLE IF NOT EXISTS) avant chaque operation.
 * Une base ancienne, ou restauree depuis une vieille sauvegarde, reste donc
 * utilisable sans migration. Supprimer un compte ou une categorie supprime
 * ses recurrences (ON DELETE CASCADE).
 */
class RecurrenceRepository final : public SqlRepository<Recurrence>
{
public:
    QVector<std::shared_ptr<Recurrence>> trouverTous() const override;
    std::shared_ptr<Recurrence> trouverParId(int id) const override;
    void sauvegarder(Recurrence &entite) override;
    void supprimer(int id) override;

private:
    /** @brief Cree la table et son index s'ils n'existent pas encore. */
    void assurerTable() const;

    QString nomTable() const override;
    QStringList colonnes() const override;
    void lierValeurs(QSqlQuery &requete, const Recurrence &entite) const override;
    std::shared_ptr<Recurrence> versEntite(const QSqlRecord &ligne) const override;
    QString nomEntite() const override;
};

#endif // RECURRENCEREPOSITORY_H
