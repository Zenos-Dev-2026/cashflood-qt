#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include "core/entite.h"

#include <QString>

#include <memory>

/**
 * @brief Titre suivi en bourse : une action (Sonatel, Apple...) ou un fonds indiciel.
 *
 * Le symbole sert aussi au telechargement automatique (format Stooq : « aapl.us »,
 * « ^spx »). Pour la BRVM, les cours s'importent depuis un fichier CSV.
 */
class Instrument final : public Entite
{
public:
    Instrument(int id, const QString &symbole, const QString &nom, const QString &devise);

    QString symbole() const { return m_symbole; }
    QString nom() const { return m_nom; }
    QString devise() const { return m_devise; }

    bool estValide(QString *erreur = nullptr) const override;
    QString description() const override;

private:
    QString m_symbole;
    QString m_nom;
    QString m_devise;
};

using InstrumentPtr = std::shared_ptr<Instrument>;

#endif // INSTRUMENT_H
