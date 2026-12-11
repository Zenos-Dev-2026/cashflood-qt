#include "categorieservice.h"

#include "exceptions.h"

#include <QObject>
#include <Qt>

/** @brief Initialise le service avec les repositories injectes. */
CategorieService::CategorieService(IRepository<Categorie> *depotCategories,
                                   IRepository<Transaction> *depotTransactions,
                                   QObject *parent)
    : QObject(parent),
      m_depotCategories(depotCategories),
      m_depotTransactions(depotTransactions)
{
}

QVector<std::shared_ptr<Categorie> > CategorieService::categories() const
{
    if (!m_depotCategories) {
        return QVector<std::shared_ptr<Categorie> >();
    }
    return m_depotCategories->trouverTous();
}

std::shared_ptr<Categorie> CategorieService::categorie(int id) const
{
    if (!m_depotCategories) {
        throw EntiteIntrouvableException(QObject::tr("Dépôt de catégories indisponible."));
    }
    const std::shared_ptr<Categorie> resultat = m_depotCategories->trouverParId(id);
    if (!resultat) {
        throw EntiteIntrouvableException(
            QObject::tr("Catégorie introuvable (n° %1).").arg(id));
    }
    return resultat;
}

void CategorieService::ajouter(Categorie &categorie)
{
    if (!m_depotCategories) {
        throw ValidationException(QObject::tr("Dépôt de catégories indisponible."));
    }
    QString erreur;
    if (!categorie.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    verifierUnicite(categorie);
    m_depotCategories->sauvegarder(categorie);
    emit donneesModifiees();
}

void CategorieService::modifier(Categorie &categorie)
{
    if (!m_depotCategories) {
        throw ValidationException(QObject::tr("Dépôt de catégories indisponible."));
    }
    const std::shared_ptr<Categorie> existante =
        categorie.id() > 0 ? m_depotCategories->trouverParId(categorie.id()) : nullptr;
    if (!existante) {
        throw EntiteIntrouvableException(
            QObject::tr("Catégorie non enregistrée : modification impossible."));
    }
    QString erreur;
    if (!categorie.estValide(&erreur)) {
        throw ValidationException(erreur);
    }
    int nombre = 0;
    if (existante->nature() != categorie.nature() && estUtilisee(categorie.id(), &nombre)) {
        throw ValidationException(
            QObject::tr("La catégorie « %1 » contient déjà %2 transaction(s) : "
                        "sa nature (revenu ou dépense) ne peut plus changer.")
                .arg(existante->nom()).arg(nombre));
    }
    verifierUnicite(categorie);
    m_depotCategories->sauvegarder(categorie);
    emit donneesModifiees();
}

void CategorieService::supprimer(int id, int idRemplacement)
{
    const std::shared_ptr<Categorie> cible = categorie(id);

    int nombre = 0;
    if (estUtilisee(id, &nombre) && nombre > 0) {
        if (idRemplacement <= 0 || idRemplacement == id) {
            throw ValidationException(
                QObject::tr("La categorie « %1 » est utilisee par %2 transaction(s). "
                            "Choisissez une categorie de remplacement.")
                    .arg(cible->nom()).arg(nombre));
        }
        const std::shared_ptr<Categorie> remplacement = categorie(idRemplacement);
        if (remplacement->nature() != cible->nature()) {
            throw ValidationException(
                QObject::tr("La categorie de remplacement doit avoir la meme nature que « %1 ».")
                    .arg(cible->nom()));
        }
        reaffecter(id, idRemplacement);
    }

    m_depotCategories->supprimer(id);
    emit donneesModifiees();
}

bool CategorieService::estUtilisee(int categorieId, int *nombre) const
{
    int compte = 0;
    if (m_depotTransactions) {
        const QVector<std::shared_ptr<Transaction> > liste = m_depotTransactions->trouverTous();
        for (const std::shared_ptr<Transaction> &transaction : liste) {
            if (transaction && transaction->categorieId() == categorieId) {
                ++compte;
            }
        }
    }
    if (nombre) {
        *nombre = compte;
    }
    return compte > 0;
}

void CategorieService::reaffecter(int categorieSource, int categorieCible)
{
    if (!m_depotTransactions || categorieSource <= 0 || categorieCible <= 0
        || categorieSource == categorieCible) {
        return;
    }
    const std::shared_ptr<Categorie> source = categorie(categorieSource);
    const std::shared_ptr<Categorie> cible = categorie(categorieCible);
    if (source->nature() != cible->nature()) {
        throw ValidationException(
            QObject::tr("La categorie de remplacement doit avoir la meme nature que « %1 ».")
                .arg(source->nom()));
    }
    const QVector<std::shared_ptr<Transaction> > liste = m_depotTransactions->trouverTous();
    for (const std::shared_ptr<Transaction> &transaction : liste) {
        if (transaction && transaction->categorieId() == categorieSource) {
            transaction->setCategorieId(categorieCible);
            m_depotTransactions->sauvegarder(*transaction);
        }
    }
    emit donneesModifiees();
}

QVector<std::shared_ptr<Transaction> > CategorieService::transactions(
    const FiltreTransaction &filtre) const
{
    QString erreur;
    if (!filtre.estCoherent(&erreur)) {
        throw ValidationException(erreur);
    }

    QVector<std::shared_ptr<Transaction> > resultat;
    if (!m_depotTransactions) {
        return resultat;
    }
    const QVector<std::shared_ptr<Transaction> > liste = m_depotTransactions->trouverTous();
    for (const std::shared_ptr<Transaction> &transaction : liste) {
        if (transaction && filtre.correspond(*transaction)) {
            resultat.append(transaction);
        }
    }
    return resultat;
}

void CategorieService::verifierUnicite(const Categorie &categorie) const
{
    if (!m_depotCategories) {
        return;
    }
    const QVector<std::shared_ptr<Categorie> > liste = m_depotCategories->trouverTous();
    for (const std::shared_ptr<Categorie> &autre : liste) {
        if (autre && autre->id() != categorie.id()
            && autre->nom().compare(categorie.nom(), Qt::CaseInsensitive) == 0
            && autre->nature() == categorie.nature()) {
            throw ValidationException(
                QObject::tr("Une catégorie du même type porte déjà le nom « %1 ».")
                    .arg(categorie.nom()));
        }
    }
}
