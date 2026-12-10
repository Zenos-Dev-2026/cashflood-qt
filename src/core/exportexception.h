#ifndef EXPORTEXCEPTION_H
#define EXPORTEXCEPTION_H

#include "cashfloodexception.h"

/** @brief Erreur pendant un export ou un import de fichier (fichier illisible, format invalide). */
class ExportException final : public CashfloodException
{
public:
    explicit ExportException(const QString &message) : CashfloodException(message) {}
};

#endif // EXPORTEXCEPTION_H
