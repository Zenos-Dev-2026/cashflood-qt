#include "categorierepository.h"

QString CategorieRepository::nomTable() const{
    return "categories";
}
QString CategorieRepository::nomEntite() const{
    return QObject::tr("Catégorie");
}
QStringList CategorieRepository::colonnes() const{
    QStringList nomColonne={"nom","nature","couleur","icone"};
    return nomColonne;
}
void CategorieRepository::lierValeurs(QSqlQuery &requete, const Categorie &entite) const{
    QVariant null=QVariant::String;
    requete.addBindValue(entite.nom());
    requete.addBindValue(static_cast<int>(entite.nature()));
    if(entite.couleur().isValid()){
        requete.addBindValue(entite.couleur().name());
    }
    else{
        requete.addBindValue(null);
    }
    if(entite.icone().isEmpty()){
        requete.addBindValue(null);
    }
    else{
        requete.addBindValue(entite.icone());
    }
}
std::shared_ptr<Categorie> CategorieRepository::versEntite(const QSqlRecord &ligne) const{
    int id = ligne.value("id").toInt();
    QString nom = ligne.value("nom").toString();
    int nature=ligne.value("nature").toInt();
    if(nature != static_cast<int>(NatureCategorie::Revenu) && nature != static_cast<int>(NatureCategorie::Depense)){
            throw BaseDeDonneesException(QObject::tr("lecture d'une catégorie"),
                QObject::tr("nature inconnue (%1) pour la catégorie %2").arg(QString::number(nature), QString::number(id)));
    }
    QColor couleur;
    if(!ligne.value("couleur").toString().isEmpty()){
        couleur=ligne.value("couleur").toString();
    }
    QString icone = ligne.value("icone").toString();
    return std::make_shared<Categorie>(id,nom,static_cast<NatureCategorie>(nature),couleur,icone);
}
