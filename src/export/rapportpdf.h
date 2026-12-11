#ifndef RAPPORTPDF_H
#define RAPPORTPDF_H

#include "export/rapportmensuel.h"

#include <QImage>
#include <QString>

/**
 * @brief Met en page un RapportMensuel dans un fichier PDF A4.
 *
 * Le contenu est decrit en HTML puis imprime avec QTextDocument dans un
 * QPdfWriter : la pagination et les numeros de page sont geres par Qt.
 * Le graphique des depenses par categorie est dessine avec QPainter.
 */
class RapportPdf
{
public:
    /**
     * @brief Ecrit le rapport dans le fichier indique (remplace s'il existe).
     * @throws ExportException si le fichier ne peut pas etre ecrit.
     */
    void ecrire(const RapportMensuel &rapport, const QString &chemin) const;

    /** @brief Montant lisible : « 12 500 FCFA » (espaces insecables). */
    static QString montant(qint64 valeur);

private:
    QString html(const RapportMensuel &rapport) const;
    QString enTete(const RapportMensuel &rapport) const;
    QString indicateurs(const RapportMensuel &rapport) const;
    QString synthese(const RapportMensuel &rapport) const;
    QString sectionCategories(const RapportMensuel &rapport) const;
    QString sectionBudgets(const RapportMensuel &rapport) const;
    QString sectionComptes(const RapportMensuel &rapport) const;
    QString sectionOperations(const RapportMensuel &rapport) const;
    /** @brief Barres horizontales des depenses par categorie (6 premieres + « Autres »). */
    QImage graphiqueCategories(const RapportMensuel &rapport) const;

    static QString titreSection(const QString &titre);
    static QString evolution(qint64 maintenant, qint64 avant, bool hausseFavorable,
                             const QString &moisAvant);
};

#endif // RAPPORTPDF_H
