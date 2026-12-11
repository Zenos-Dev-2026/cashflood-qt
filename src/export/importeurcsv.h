#ifndef IMPORTEURCSV_H
#define IMPORTEURCSV_H

#include "export/ligneexport.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

/**
 * @brief Relit un fichier CSV au format de CsvExporter et valide chaque ligne.
 *
 * Tout le fichier est verifie avant d'importer quoi que ce soit : la moindre
 * ligne invalide est signalee et rien n'est ajoute (pas d'import partiel).
 */
class ImporteurCsv final
{
public:
    /**
     * @param comptes    noms de comptes connus (en minuscules) -> id
     * @param categories noms de categories connus (en minuscules) -> id
     */
    ImporteurCsv(QHash<QString, int> comptes, QHash<QString, int> categories);

    /**
     * @brief Lit et valide le fichier.
     * @return true si toutes les lignes sont valides ; sinon erreurs() les decrit.
     * @throw ExportException si le fichier ne peut pas etre ouvert.
     */
    bool lire(const QString &chemin);

    const QVector<LigneExport> &lignes() const { return m_lignes; }
    const QStringList &erreurs() const { return m_erreurs; }
    int idCompte(const QString &nom) const { return m_comptes.value(nom.toLower(), -1); }
    int idCategorie(const QString &nom) const { return m_categories.value(nom.toLower(), -1); }

private:
    /** @brief Decoupe une ligne CSV en champs, en respectant les guillemets. */
    static QStringList decouper(const QString &ligne);
    /**
     * @brief Extrait l'enregistrement qui commence a @p pos : il s'arrete au premier
     * saut de ligne hors guillemets, donc un champ protege peut tenir sur plusieurs lignes.
     * Avance @p pos apres l'enregistrement et @p numero du nombre de lignes consommees.
     */
    static QString extraireEnregistrement(const QString &contenu, int &pos, int &numero);
    void analyserLigne(const QStringList &champs, int numero);

    QHash<QString, int> m_comptes;
    QHash<QString, int> m_categories;
    QVector<LigneExport> m_lignes;
    QStringList m_erreurs;
};

#endif // IMPORTEURCSV_H
