#include "compterepository.h"

QString CompteRepository::nomTable() const{
    return "comptes";
}
QString CompteRepository::nomEntite() const{
    return QObject::tr("Compte");
}
QStringList CompteRepository::colonnes() const{
    QStringList nomColonne={"nom","type","solde_initial","position","couleur"};
    return nomColonne;
}
void CompteRepository::lierValeurs(QSqlQuery &requete, const Compte &entite) const{
    QVariant null=QVariant::String;
    requete.addBindValue(entite.nom());
    requete.addBindValue(static_cast<int>(entite.type()));
    requete.addBindValue(entite.soldeInitial());
    requete.addBindValue(entite.position());
    if(entite.couleur().isValid()){
        requete.addBindValue(entite.couleur().name());
    }
    else{
        requete.addBindValue(null);
    }
}
std::shared_ptr<Compte> CompteRepository::versEntite(const QSqlRecord &ligne) const{
    int id = ligne.value("id").toInt();
    const QString nom = ligne.value("nom").toString();
    int type=ligne.value("type").toInt();
    if(type < static_cast<int>(TypeCompte::MobileMoney) || type > static_cast<int>(TypeCompte::Autre)){
        throw BaseDeDonneesException(QObject::tr("lecture d'un compte"),
            QObject::tr("type de compte inconnu (%1) pour le compte %2").arg(QString::number(type), QString::number(id)));
    }
    qint64 solde_initial=ligne.value("solde_initial").toLongLong();
    int position = ligne.value("position").toInt();
    QColor couleur;
    if(!ligne.value("couleur").toString().isEmpty()){
        couleur=ligne.value("couleur").toString();
    }
    std::shared_ptr<Compte> compte=std::make_shared<Compte>(id);
    compte->setNom(nom);
    compte->setType(static_cast<TypeCompte>(type));
    compte->setSoldeInitial(solde_initial);
    compte->setPosition(position);
    compte->setCouleur(couleur);
    return compte;
}
