#ifndef INSTRUMENTREPOSITORY_H
#define INSTRUMENTREPOSITORY_H

#include "bourse/instrument.h"
#include "data/sqlrepository.h"

/**
 * @brief Acces SQL aux titres suivis (table « instruments »).
 *
 * Cree a la demande les tables « instruments » et « cours » (historique,
 * supprime avec son titre par ON DELETE CASCADE).
 */
class InstrumentRepository final : public SqlRepository<Instrument>
{
public:
    QVector<std::shared_ptr<Instrument>> trouverTous() const override;
    std::shared_ptr<Instrument> trouverParId(int id) const override;
    void sauvegarder(Instrument &entite) override;
    void supprimer(int id) override;

    /** @brief Cree les tables du module Bourse si elles n'existent pas. */
    static void assurerTables();

private:
    QString nomTable() const override;
    QStringList colonnes() const override;
    void lierValeurs(QSqlQuery &requete, const Instrument &entite) const override;
    std::shared_ptr<Instrument> versEntite(const QSqlRecord &ligne) const override;
    QString nomEntite() const override;
};

#endif // INSTRUMENTREPOSITORY_H
