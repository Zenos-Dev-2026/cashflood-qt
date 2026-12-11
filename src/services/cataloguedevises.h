#ifndef CATALOGUEDEVISES_H
#define CATALOGUEDEVISES_H

#include "models/devise.h"

#include <QHash>
#include <QVector>

/**
 * @brief Toutes les monnaies du monde connues de Qt (environ 150), sans liste ecrite a la main.
 *
 * Le catalogue parcourt les QLocale disponibles et retient chaque code ISO 4217
 * une seule fois, avec son nom en francais quand une locale francaise l'utilise,
 * sinon en anglais. Il est construit une fois puis partage (Singleton).
 */
class CatalogueDevises
{
public:
    static const CatalogueDevises &instance();

    /** @brief Toutes les devises, triees par code ; le franc CFA (XOF) en premier. */
    const QVector<Devise> &devises() const { return m_devises; }
    /** @brief La devise du code donne, ou une devise portant seulement ce code. */
    Devise devise(const QString &code) const;

private:
    CatalogueDevises();
    CatalogueDevises(const CatalogueDevises &) = delete;
    CatalogueDevises &operator=(const CatalogueDevises &) = delete;

    QVector<Devise> m_devises;
    QHash<QString, int> m_index;
};

#endif // CATALOGUEDEVISES_H
