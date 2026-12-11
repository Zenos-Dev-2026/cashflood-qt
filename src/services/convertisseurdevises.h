#ifndef CONVERTISSEURDEVISES_H
#define CONVERTISSEURDEVISES_H

#include "data/tauxchangerepository.h"
#include "models/devise.h"

#include <QString>
#include <QVector>

/**
 * @brief Conversion entre le franc CFA et n'importe quelle devise du monde.
 *
 * Les comptes restent tenus en FCFA : ce service sert a afficher un montant dans
 * une autre monnaie et a convertir une somme. Les parites fixees par traite
 * (FCFA/euro 655,957 ; FCFA d'Afrique centrale ; franc comorien ; escudo
 * cap-verdien) sont integrees et non modifiables. Les autres taux sont saisis par
 * l'utilisateur (l'application fonctionne hors ligne) et dates.
 */
class ConvertisseurDevises
{
public:
    explicit ConvertisseurDevises(TauxChangeRepository *depot);

    /** @brief Valeur de 1 unite de la devise en FCFA ; 0 si le taux est inconnu. */
    double taux(const QString &code) const;
    /** @brief Vrai pour une parite fixe (non modifiable). */
    static bool estFixe(const QString &code);
    /** @brief Taux connus : parites fixes puis taux saisis, avec leur date. */
    QVector<TauxChangeRepository::Taux> tauxConnus() const;

    /**
     * @brief Convertit un montant d'une devise a une autre en passant par le FCFA.
     * @throws ValidationException si le taux de l'une des deux devises est inconnu.
     */
    double convertir(double montant, const QString &de, const QString &vers) const;

    /**
     * @brief Enregistre « 1 code = valeur FCFA » a la date du jour.
     * @throws ValidationException si la valeur est nulle ou la parite fixe.
     */
    void definirTaux(const QString &code, double valeur);

    /** @brief Montant ecrit avec le symbole et les decimales de la devise : « 1 905,61 € ». */
    static QString formater(double montant, const QString &code);

private:
    /** @brief Parite fixe en FCFA, ou 0 si la devise n'en a pas. */
    static double pariteFixe(const QString &code);

    TauxChangeRepository *m_depot;
};

#endif // CONVERTISSEURDEVISES_H
