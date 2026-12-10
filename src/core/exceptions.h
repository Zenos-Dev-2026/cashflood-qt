#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

/**
 * @file exceptions.h
 * @brief Point d'entree unique vers la hierarchie des exceptions de Cashflood.
 *
 * Regroupe CashfloodException et ses classes filles (BaseDeDonneesException,
 * ValidationException, EntiteIntrouvableException) pour les couches qui
 * veulent tout attraper avec un seul include.
 */

#include "cashfloodexception.h"
#include "basededonneesexception.h"
#include "validationexception.h"
#include "entiteintrouvableexception.h"

#endif // EXCEPTIONS_H
