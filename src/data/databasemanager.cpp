#include "data/databasemanager.h"
#include "core/basededonneesexception.h"
#include "core/cashfloodexception.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QDir>
#include <QVariant>
#include <QFile>
#include <QStringList>
#include <QFileInfo>
#include <QDateTime>
#include <QVector>
#include <QPair>
DatabaseManager::DatabaseManager(){}
void DatabaseManager::ouvrirConnexion(const QString &chemin){
    if(QSqlDatabase::contains()){
        throw BaseDeDonneesException("ouverture de la base","Base de données déjà ouverte");
    }
    QString erreurtexte;
    bool erreur=false;
    {
        QSqlDatabase base = QSqlDatabase::addDatabase("QSQLITE");
        base.setDatabaseName(chemin);
        if(!base.open()){
            erreur=true;
            erreurtexte=base.lastError().text();
        }
    }
    if(erreur){
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
        throw BaseDeDonneesException("ouverture de la base",erreurtexte);
    }
}
void DatabaseManager::executer(const QString &instruction, const QString &contexte){
    QSqlQuery requete;
    bool succes;
    succes = requete.exec(instruction);
    if(!succes){
        throw BaseDeDonneesException(contexte,requete.lastError().text());
    }
}
void DatabaseManager::activerClesEtrangeres(){
    executer("PRAGMA foreign_keys = ON","Activation des clés étrangères");
}
void DatabaseManager::fermer(){
    if(QSqlDatabase::contains()){
       {
            QSqlDatabase base = QSqlDatabase::database(QSqlDatabase::defaultConnection,false);
            base.close();
       }
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);

    }
    m_ouverte=false;
    m_profondeurTransaction=0;
    m_annulationDemandee=false;
}
DatabaseManager& DatabaseManager::instance(){
    static DatabaseManager manager;
    return manager;
}
bool DatabaseManager::estOuverte() const{
    return m_ouverte;
}
void DatabaseManager::ouvrir(const QString &chemin){
    QString copie;
    bool recreation=false;
    for(int i=0;i<2;i++){
        QString cheminFinal=chemin;
        bool corrompu=false;
        if(cheminFinal.isEmpty()){
            cheminFinal=cheminParDefaut();
        }
        ouvrirConnexion(cheminFinal);
        try{
            activerClesEtrangeres();
            int version=0;
            {
                QSqlQuery requete;
                if(!requete.exec("PRAGMA user_version")){
                    int code = requete.lastError().nativeErrorCode().toInt() & 0xFF;
                    if (code == 26 || code == 11) {
                        corrompu = true;
                    }
                    else {
                        throw BaseDeDonneesException("lecture de la version du schéma",requete.lastError().text());
                    }
                }
                else{
                    if(!requete.next()){
                        throw BaseDeDonneesException("lecture de la version du schéma","aucun résultat renvoyé pour la version");
                    }
                    version = requete.value(0).toInt();
                    requete.finish();
                }
                // L'en-tête peut être valide alors que des pages internes sont abîmées :
                // user_version répond alors normalement. quick_check parcourt la base.
                if(!corrompu && version!=0){
                    QSqlQuery controle;
                    if(!controle.exec("PRAGMA quick_check")){
                        int code = controle.lastError().nativeErrorCode().toInt() & 0xFF;
                        if (code == 26 || code == 11) {
                            corrompu = true;
                        }
                        else {
                            throw BaseDeDonneesException("contrôle d'intégrité de la base",controle.lastError().text());
                        }
                    }
                    else if(!controle.next() || controle.value(0).toString().compare("ok",Qt::CaseInsensitive)!=0){
                        corrompu = true;
                    }
                }
            }
            if(corrompu){
                QFileInfo info(cheminFinal);
                QFileInfo infodossier=info.absolutePath();
                QString nomSauvegarde=QString(info.absolutePath()+"/"+info.completeBaseName()+"_corrompue_"+QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")+"."+info.suffix());
                QStringList compagnon;
                compagnon.append("-journal");
                compagnon.append("-wal");
                compagnon.append("-shm");
                if(i!=0){
                     throw BaseDeDonneesException("Vérification de l'étape d'ouverture","la base est encore corrompue après sa recréation");
                }
                if(!QFile::exists(cheminFinal)){
                    throw BaseDeDonneesException("Vérification de l'existence du fichier","Le fichier n'existe pas");
                }
                if(QFile::exists(nomSauvegarde)){
                    throw BaseDeDonneesException("Vérification de l'existence du fichier de sauvegarde","Le fichier existe déjà");
                }
                if(!chemin.isEmpty()){
                    throw BaseDeDonneesException("Vérification de l'existence d'un chemin donné par l'utilisateur","chemin imposé par l'appelant, le fichier n'est pas déplacé");
                }
                if(!infodossier.isWritable()){
                    throw BaseDeDonneesException("récupération de la base","Dossier de la base non modifiable");
                }
                fermer();
                if(QSqlDatabase::contains()){
                    throw BaseDeDonneesException("Fermeture de la base de données","Echec de la fermeture");
                }
                if(!QFile::rename(cheminFinal,nomSauvegarde)){
                    throw BaseDeDonneesException("récupération de la base","Renommage échoué");
                }
                for(QString &compagne: compagnon){
                    if(QFile::exists(cheminFinal+compagne)){
                        if(!QFile::rename(cheminFinal+compagne,nomSauvegarde+compagne)){
                            throw BaseDeDonneesException("Modification du nom du fichier compagnon "+cheminFinal+compagne,"Renommage échoué");
                        }
                    }
                }
                if(QFile::exists(cheminFinal)){
                    throw BaseDeDonneesException("Vérification de la réussite de la modification du nom du dossier","Fichier toujours existant");
                }
                recreation=true;
                copie=nomSauvegarde;
                continue;
            }
            if(version==0){
                commencerTransaction();
                bool validationLancee=false;
                try{
                    creerSchema();
                    insererDonneesInitiales();
                    executer(QString("PRAGMA user_version = %1").arg(VERSION_SCHEMA),"écriture de la version du schéma");
                    validationLancee=true;
                    validerTransaction();
                }catch(...){
                    if(!validationLancee){
                        annulerTransactionSecurise();
                    }
                    throw;
                }
            }
            m_baseRecreee=recreation;
            m_copieSauvegarde=copie;
            m_ouverte=true;
            return ;
        }catch(const CashfloodException&){
            fermer();
            throw ;
        }
    }

}
QString DatabaseManager::cheminParDefaut() const{
    QString chemin = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if(chemin.isEmpty()){
        throw BaseDeDonneesException("Recherche du chemin de la base de données", "Aucun chemin trouvé");
    }
    QDir dossier=chemin;
    if(!dossier.mkpath(".")){
        throw BaseDeDonneesException("Création du dossier et parents manquants","Echec de la création du dossier");
    }
    return dossier.filePath("cashflood.db");
}
void DatabaseManager::creerSchema(){
    QString devises = "CREATE TABLE IF NOT EXISTS devises("
            "code          TEXT PRIMARY KEY,"
            "nom           TEXT NOT NULL,"
            "symbole       TEXT,"
            "decimales     INTEGER NOT NULL"
        ");";
    executer(devises,"création de la table devises");
    QString compte = "CREATE TABLE IF NOT EXISTS comptes("
                "id            INTEGER PRIMARY KEY AUTOINCREMENT,"
                "nom           TEXT NOT NULL UNIQUE,"
                "type          INTEGER NOT NULL CHECK (type BETWEEN 0 AND 4),"
                "solde_initial INTEGER NOT NULL DEFAULT 0,"
                "position      INTEGER NOT NULL,"
                "couleur       TEXT,"
                "devise        TEXT NOT NULL DEFAULT 'XOF' REFERENCES devises(code)"
            ");";
    executer(compte, "création de la table comptes");
    QString categories = "CREATE TABLE IF NOT EXISTS categories ("
                         "id            INTEGER PRIMARY KEY AUTOINCREMENT,"
                         "nom           TEXT NOT NULL,"
                         "nature        INTEGER NOT NULL CHECK (nature IN (0, 1)),"
                         "couleur       TEXT,"
                         "icone         TEXT,"
                         "UNIQUE        (nom, nature)"
                     ");";
    executer(categories, "création de la table categories");
    QString transaction = "CREATE TABLE IF NOT EXISTS transactions ("
                          "id            INTEGER PRIMARY KEY AUTOINCREMENT,"
                          "compte_id     INTEGER NOT NULL REFERENCES comptes(id)     ON DELETE CASCADE,"
                          "categorie_id  INTEGER NOT NULL REFERENCES categories(id)  ON DELETE RESTRICT,"
                          "type          INTEGER NOT NULL CHECK (type IN (0, 1)),"
                          "montant       INTEGER NOT NULL CHECK (montant > 0),"
                          "date          TEXT NOT NULL,"
                          "libelle       TEXT"
                      ");";
    executer(transaction, "création de la table transactions");
    QString budgets = "CREATE TABLE IF NOT EXISTS budgets("
                      "id            INTEGER PRIMARY KEY AUTOINCREMENT,"
                      "nom           TEXT NOT NULL,"
                      "plafond       INTEGER NOT NULL CHECK (plafond  > 0),"
                      "periode       INTEGER NOT NULL CHECK (periode BETWEEN 0 AND 2),"
                      "date_debut    TEXT NOT NULL,"
                      "devise        TEXT NOT NULL DEFAULT 'XOF' REFERENCES devises(code)"
                  ");";
    executer(budgets, "création de la table budgets");
    QString budgetscategories = "CREATE TABLE IF NOT EXISTS budget_categories ("
                                "budget_id     INTEGER NOT NULL REFERENCES budgets(id)     ON DELETE CASCADE,"
                                "categorie_id  INTEGER NOT NULL REFERENCES categories(id)  ON DELETE CASCADE,"
                                "PRIMARY KEY   (budget_id, categorie_id)"
                            ");";
    executer(budgetscategories,"création de la table budget_categories");
    QString tauxchange = "CREATE TABLE IF NOT EXISTS taux_change ("
                         "devise_source TEXT NOT NULL REFERENCES devises(code),"
                         "devise_cible  TEXT NOT NULL REFERENCES devises(code),"
                         "taux          REAL NOT NULL CHECK (taux > 0),"
                         "date          TEXT NOT NULL,"
                         "source        TEXT NOT NULL DEFAULT 'manuel',"
                         "PRIMARY KEY (devise_source, devise_cible, date)"
                     ");";
    executer(tauxchange,"création de la table taux_change");
    QString idxtrdate = "CREATE INDEX IF NOT EXISTS idx_tr_date      ON transactions(date);";
    executer(idxtrdate,"création de l'index idx_tr_date");
    QString idxtrcompte = "CREATE INDEX IF NOT EXISTS idx_tr_compte    ON transactions(compte_id);";
    executer(idxtrcompte,"création de l'index idx_tr_compte");
}
void DatabaseManager::commencerTransaction(){
    if(m_profondeurTransaction==0){
        QSqlDatabase base = QSqlDatabase::database(QSqlDatabase::defaultConnection,false);
        if(!base.transaction()){
            throw BaseDeDonneesException("Lancement de la transaction",base.lastError().text());
        }
        m_annulationDemandee=false;
    }
    ++m_profondeurTransaction;
}
void DatabaseManager::validerTransaction(){
    if(m_profondeurTransaction<=0){
        throw BaseDeDonneesException("Validation de la transaction","aucune transaction en cours");
    }
    --m_profondeurTransaction;
    if(m_profondeurTransaction>0){
        return;
    }
    QSqlDatabase base = QSqlDatabase::database(QSqlDatabase::defaultConnection,false);
    if(m_annulationDemandee){
        m_annulationDemandee=false;
        base.rollback();
        throw BaseDeDonneesException("Validation de la transaction","une opération interne a demandé l'annulation de la transaction");
    }
    if(!base.commit()){
        const QString detail=base.lastError().text();
        base.rollback();
        throw BaseDeDonneesException("Validation de la transaction",detail);
    }
}
void DatabaseManager::annulerTransaction(){
    if(m_profondeurTransaction<=0){
        throw BaseDeDonneesException("Annulation de la transaction","aucune transaction en cours");
    }
    --m_profondeurTransaction;
    if(m_profondeurTransaction>0){
        m_annulationDemandee=true;
        return;
    }
    m_annulationDemandee=false;
    QSqlDatabase base = QSqlDatabase::database(QSqlDatabase::defaultConnection,false);
    if(!base.rollback()){
        throw BaseDeDonneesException("Annulation de la transaction",base.lastError().text());
    }
}
void DatabaseManager::annulerTransactionSecurise(){
    try{
        annulerTransaction();
    }catch(const CashfloodException&){

    }
}
void DatabaseManager::insererDonneesInitiales(){
    QSqlQuery inserer;
    if(!inserer.prepare("INSERT INTO devises (code,nom,symbole,decimales) VALUES (:code, :nom, :symbole, :decimales)"))
        throw BaseDeDonneesException("préparation de l'insertion des devises", inserer.lastError().text());
    inserer.bindValue(":code", "XOF");
    inserer.bindValue(":nom", "Franc CFA");
    inserer.bindValue(":symbole", "FCFA");
    inserer.bindValue(":decimales", 0);
    if(!inserer.exec())
        throw BaseDeDonneesException("insertion de la devise XOF", inserer.lastError().text());
    inserer.bindValue(":code", "EUR");
    inserer.bindValue(":nom", "Euro");
    inserer.bindValue(":symbole", "€");
    inserer.bindValue(":decimales", 2);
    if(!inserer.exec())
        throw BaseDeDonneesException("insertion de la devise EUR", inserer.lastError().text());

    const QVector<QPair<QString,int>> categories = {
        {"Salaire",0}, {"Alimentation",1}, {"Transport",1}, {"Logement",1},
        {"Santé",1}, {"Loisirs",1}, {"Imprévu",1},
        {"Prime",0}, {"Cadeau",0}, {"Autres revenus",0},
        {"Éducation",1}, {"Vêtements",1}
    };
    if(!inserer.prepare("INSERT INTO categories (nom,nature) VALUES (:nom, :nature)"))
        throw BaseDeDonneesException("préparation de l'insertion des categories", inserer.lastError().text());
    for(const QPair<QString,int> &categorie : categories){
        inserer.bindValue(":nom", categorie.first);
        inserer.bindValue(":nature", categorie.second);
        if(!inserer.exec())
            throw BaseDeDonneesException("insertion de la catégorie "+categorie.first, inserer.lastError().text());
    }

    if(!inserer.prepare("INSERT INTO  taux_change (devise_source, devise_cible, taux, date , source) VALUES (:devise_source, :devise_cible, :taux, :date , :source)"))
        throw BaseDeDonneesException("préparation de l'insertion du taux_change", inserer.lastError().text());
    inserer.bindValue(":devise_source", "EUR");
    inserer.bindValue(":devise_cible", "XOF");
    inserer.bindValue(":taux", 655.957);
    inserer.bindValue(":date", "1999-01-01");
    inserer.bindValue(":source", "manuel");
    if(!inserer.exec())
        throw BaseDeDonneesException("insertion du taux_change entre L'EURO et le Franc CFA", inserer.lastError().text());
}
void DatabaseManager::reinitialiserDonnees(){
    if(!m_ouverte){
        throw BaseDeDonneesException("réinitialisation des données","la base n'est pas ouverte");
    }
    commencerTransaction();
    bool validationLancee=false;
    try{
        // Tables creees a la demande par leur repository : videes seulement si elles existent.
        // Les cours avant les titres, le reste avant les comptes qu'il reference.
        for(const QString &table : {QStringLiteral("cours"),QStringLiteral("instruments"),
                                    QStringLiteral("recurrences"),QStringLiteral("virements"),
                                    QStringLiteral("objectifs")}){
            QSqlQuery existe;
            existe.prepare("SELECT 1 FROM sqlite_master WHERE type='table' AND name=?");
            existe.addBindValue(table);
            if(!existe.exec()){
                throw BaseDeDonneesException("recherche de la table "+table,existe.lastError().text());
            }
            if(existe.next()){
                executer("DELETE FROM "+table,"vidage de "+table);
            }
        }
        executer("DELETE FROM budget_categories","vidage de budget_categories");
        executer("DELETE FROM transactions","vidage de transactions");
        executer("DELETE FROM budgets","vidage de budgets");
        executer("DELETE FROM comptes","vidage de comptes");
        executer("DELETE FROM categories","vidage de categories");
        executer("DELETE FROM taux_change","vidage de taux_change");
        executer("DELETE FROM devises","vidage de devises");
        executer("DELETE FROM sqlite_sequence","remise à zéro des identifiants");
        insererDonneesInitiales();
        validationLancee=true;
        validerTransaction();
    }catch(...){
        if(!validationLancee){
            annulerTransactionSecurise();
        }
        throw;
    }
}
DatabaseManager::~DatabaseManager(){
    if(QCoreApplication::instance()!=nullptr){
        fermer();
    }
}
