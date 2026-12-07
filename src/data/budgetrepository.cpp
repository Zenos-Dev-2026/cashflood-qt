#include "budgetrepository.h"
QString BudgetRepository::nomTable() const{
    return "budgets";
}
QString BudgetRepository::nomEntite() const{
    return QObject::tr("Budget");
}
QStringList BudgetRepository::colonnes() const{
    QStringList nomColonne={"nom", "plafond", "periode", "date_debut"};
    return nomColonne;
}
void BudgetRepository::lierValeurs(QSqlQuery &requete, const Budget &entite) const{
    requete.addBindValue(entite.nom());
    requete.addBindValue(entite.plafond());
    requete.addBindValue(static_cast<int>(entite.periode()));
    requete.addBindValue(entite.dateDebut().toString(Qt::ISODate));
}
std::shared_ptr<Budget> BudgetRepository::versEntite(const QSqlRecord &ligne) const{
    int id = ligne.value("id").toInt();
    QString nom = ligne.value("nom").toString();
    qint64 plafond = ligne.value("plafond").toLongLong();
    const int periodeBrute = ligne.value("periode").toInt();
    if(periodeBrute < static_cast<int>(Periode::Hebdomadaire) || periodeBrute > static_cast<int>(Periode::Annuelle)){
        throw BaseDeDonneesException(QObject::tr("lecture d'un budget"),
            QObject::tr("période inconnue (%1) pour le budget %2").arg(QString::number(periodeBrute), QString::number(id)));
    }
    Periode periode = static_cast<Periode>(periodeBrute);
    QDate date = QDate::fromString(ligne.value("date_debut").toString(),Qt::ISODate);
    if(!date.isValid()){
        throw BaseDeDonneesException(QObject::tr("lecture d'un budget"),
            QObject::tr("date de début invalide pour le budget %1").arg(id));
    }
    return std::make_shared<Budget>(id,nom,plafond,periode,date);
}
void BudgetRepository::chargerCategories(Budget &entite) const{
    QSqlQuery change;
    if(!change.prepare("SELECT categorie_id FROM budget_categories WHERE budget_id = ?")){
        throw BaseDeDonneesException("Préparation du chargement de catégories",change.lastError().text());
    }
    change.addBindValue(entite.id());
    if(!change.exec()){
        throw BaseDeDonneesException("chargement de catégories",change.lastError().text());
    }
    QSet<int> local;
    while(change.next()){
        local.insert(change.value(0).toInt());
    }
    entite.setCategorieIds(local);
}
QVector<std::shared_ptr<Budget>> BudgetRepository::trouverTous() const {
       QVector<std::shared_ptr<Budget>> listeEntite = SqlRepository<Budget>::trouverTous();
       for(std::shared_ptr<Budget> &entite:listeEntite){
           if(entite!=nullptr){
               chargerCategories(*entite);
           }
       }
       return listeEntite;
}

std::shared_ptr<Budget> BudgetRepository::trouverParId(int id) const{
    std::shared_ptr<Budget> entite = SqlRepository<Budget>::trouverParId(id);
    if(entite!=nullptr){
        chargerCategories(*entite);
    }
    return entite;
}

void BudgetRepository::sauvegarder(Budget &entite){
    bool nouveau=!entite.estPersistee();
    bool validationLancee=false;
    DatabaseManager::instance().commencerTransaction();
    try {
        SqlRepository<Budget>::sauvegarder(entite);
        {
            QSqlQuery supprime;
            if(!supprime.prepare("DELETE FROM budget_categories WHERE budget_id = ?")){
                throw BaseDeDonneesException("Préparation de la suppression de catégories de budgets",supprime.lastError().text());
            }
            supprime.addBindValue(entite.id());
            if(!supprime.exec()){
                lancerErreur("suppression de catégories de budgets",supprime.lastError(),false);
            }
        }
        {
            QSqlQuery insere;
            if(!insere.prepare("INSERT INTO budget_categories (budget_id, categorie_id) VALUES (:budget, :categorie)")){
                throw BaseDeDonneesException("Préparation de l'insertion de catégories de budgets",insere.lastError().text());
            }
            for(int id: entite.categorieIds()){
                insere.bindValue(":budget",entite.id());
                insere.bindValue(":categorie",id);
                if(!insere.exec()){
                    lancerErreur("insertion de catégories de budgets",insere.lastError(),false);
                }
            }
        }
        validationLancee=true;
        DatabaseManager::instance().validerTransaction();
    }  catch (...) {
        if(!validationLancee){
            DatabaseManager::instance().annulerTransactionSecurise();
        }
        if(nouveau){
            entite.setId(0);
        }
        throw ;
    }
}

void BudgetRepository::supprimer(int id){
    bool validationLancee=false;
    DatabaseManager::instance().commencerTransaction();
    try {
        {
            QSqlQuery sup;
            if(!sup.prepare("DELETE FROM budget_categories WHERE budget_id = ?")){
                throw BaseDeDonneesException("Préparation de la suppression de catégories de budgets",sup.lastError().text());
            }
            sup.addBindValue(id);
            if(!sup.exec()){
                lancerErreur("suppression de catégories de budgets",sup.lastError(),true);
            }
        }
        SqlRepository<Budget>::supprimer(id);
        validationLancee=true;
        DatabaseManager::instance().validerTransaction();
    }  catch (...) {
        if(!validationLancee){
            DatabaseManager::instance().annulerTransactionSecurise();
        }
        throw;
    }
}
