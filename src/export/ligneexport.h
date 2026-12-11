#ifndef LIGNEEXPORT_H
#define LIGNEEXPORT_H

#include "core/types.h"

#include <QDate>
#include <QString>

/**
 * @brief Une transaction sous forme « a plat », prete a etre ecrite ou relue.
 *
 * Les comptes et categories y figurent par leur nom (et non par leur id) :
 * le fichier reste lisible par un humain et reimportable sur une autre base.
 */
struct LigneExport
{
    QDate date;
    QString libelle;
    QString compte;
    QString categorie;
    TypeTransaction type = TypeTransaction::Depense;
    qint64 montant = 0;

    /** @brief Nom du type tel qu'ecrit dans les fichiers : « Revenu » ou « Depense ». */
    QString texteType() const
    {
        return type == TypeTransaction::Revenu ? QStringLiteral("Revenu")
                                               : QStringLiteral("Depense");
    }
};

#endif // LIGNEEXPORT_H
