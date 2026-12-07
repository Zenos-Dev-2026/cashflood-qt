#include "transactionrepository.h"

QString TransactionRepository::nomTable() const{
    return "transactions";
}
QString TransactionRepository::nomEntite() const{
    return QObject::tr("Transaction");
}
QStringList TransactionRepository::colonnes() const{
    QStringList nomColonne={"compte_id", "categorie_id", "type", "montant", "date", "libelle"};
    return nomColonne;
}
void TransactionRepository::lierValeurs(QSqlQuery &requete, const Transaction &entite) const{
    requete.addBindValue(entite.compteId());
    requete.addBindValue(entite.categorieId());
    requete.addBindValue(TransactionFactory::typeVersInt(entite.type()));
    requete.addBindValue(entite.montant());
    requete.addBindValue(entite.date().toString(Qt::ISODate));
    requete.addBindValue(entite.libelle());
}
std::shared_ptr<Transaction> TransactionRepository::versEntite(const QSqlRecord &ligne) const{
    int id = ligne.value("id").toInt();
    int compte_id = ligne.value("compte_id").toInt();
    int categorie_id = ligne.value("categorie_id").toInt();
    const int typeBrut = ligne.value("type").toInt();
    if(typeBrut != static_cast<int>(TypeTransaction::Revenu) && typeBrut != static_cast<int>(TypeTransaction::Depense)){
        throw BaseDeDonneesException(QObject::tr("lecture d'une transaction"),
            QObject::tr("type inconnu (%1) pour la transaction %2").arg(QString::number(typeBrut), QString::number(id)));
    }
    TypeTransaction type = TransactionFactory::typeDepuisInt(typeBrut);
    qint64 montant = ligne.value("montant").toLongLong();
    QDate date = QDate::fromString(ligne.value("date").toString(),Qt::ISODate);
    if(!date.isValid()){
            throw BaseDeDonneesException(QObject::tr("lecture d'une transaction"),
                QObject::tr("date invalide pour la transaction %1").arg(id));
    }
    QString libelle = ligne.value("libelle").toString();
    std::shared_ptr<Transaction> transaction = TransactionFactory::creer(type,id,compte_id,categorie_id,montant,date,libelle);
    if(transaction==nullptr){
            throw BaseDeDonneesException(QObject::tr("lecture d'une transaction"),
                QObject::tr("impossible de créer la transaction %1").arg(id));
    }
    return transaction;
}
