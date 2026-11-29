#include "database.h"
#include "classifier.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QDate>
namespace {
QList<QVariantMap> rows(QSqlQuery &q) {
    QList<QVariantMap> result;
    while (q.next()) { QVariantMap row; for (int i=0;i<q.record().count();++i) row[q.record().fieldName(i)] = q.value(i); result << row; }
    return result;
}
}
bool Database::open(const QString &path) {
    db_ = QSqlDatabase::addDatabase("QSQLITE"); db_.setDatabaseName(path);
    if (!db_.open()) { error_=db_.lastError().text(); return false; }
    QSqlQuery q(db_);
    const QStringList ddl = {
        "PRAGMA foreign_keys=ON", "PRAGMA busy_timeout=5000",
        "CREATE TABLE IF NOT EXISTS appeals (id INTEGER PRIMARY KEY AUTOINCREMENT, author TEXT NOT NULL, title TEXT NOT NULL, description TEXT NOT NULL, address TEXT NOT NULL, category TEXT NOT NULL, department TEXT NOT NULL, status TEXT NOT NULL DEFAULT 'Новое', created TEXT NOT NULL, deadline TEXT NOT NULL)",
        "CREATE TABLE IF NOT EXISTS history (id INTEGER PRIMARY KEY AUTOINCREMENT, appeal_id INTEGER NOT NULL REFERENCES appeals(id), time TEXT NOT NULL DEFAULT (datetime('now','localtime')), status TEXT NOT NULL, comment TEXT NOT NULL)",
        "CREATE INDEX IF NOT EXISTS appeals_author ON appeals(author)"};
    for (const auto &sql : ddl) if (!q.exec(sql)) { error_=q.lastError().text(); return false; }
    return true;
}
int Database::create(const QString &author, const QString &title, const QString &description, const QString &address) {
    if (author.trimmed().isEmpty() || title.trimmed().isEmpty() || description.trimmed().isEmpty() || address.trimmed().isEmpty()) { error_="Заполните все поля"; return -1; }
    const auto c=classify(title+" "+description);
    if (!db_.transaction()) { error_=db_.lastError().text(); return -1; }
    QSqlQuery q(db_);
    q.prepare("INSERT INTO appeals(author,title,description,address,category,department,created,deadline) VALUES(?,?,?,?,?,?,?,?)");
    for (const auto &v : QStringList{author.trimmed(),title.trimmed(),description.trimmed(),address.trimmed(),c.category,c.department,QDate::currentDate().toString(Qt::ISODate),QDate::currentDate().addDays(c.days).toString(Qt::ISODate)}) q.addBindValue(v);
    if (!q.exec()) { error_=q.lastError().text(); db_.rollback(); return -1; }
    const int id=q.lastInsertId().toInt();
    q.prepare("INSERT INTO history(appeal_id,status,comment) VALUES(?,'Новое',?)"); q.addBindValue(id); q.addBindValue("Автоматическая классификация: "+c.category+". Направлено: "+c.department);
    if (!q.exec()) { error_=q.lastError().text(); db_.rollback(); return -1; }
    if (!db_.commit()) { error_=db_.lastError().text(); db_.rollback(); return -1; }
    return id;
}
QList<QVariantMap> Database::appeals(const QString &author, const QString &search, const QString &status) {
    QSqlQuery q(db_);
    q.prepare("SELECT * FROM appeals WHERE (?='' OR author=?) AND (?='' OR title LIKE ? OR description LIKE ? OR address LIKE ? OR CAST(id AS TEXT)=?) AND (?='' OR status=?) ORDER BY id DESC");
    q.addBindValue(author.isNull() ? QStringLiteral("") : author); q.addBindValue(author.isNull() ? QStringLiteral("") : author); q.addBindValue(search.isNull() ? QStringLiteral("") : search);
    for(int i=0;i<3;++i) q.addBindValue("%"+search+"%");
    q.addBindValue(search.isNull() ? QStringLiteral("") : search); q.addBindValue(status.isNull() ? QStringLiteral("") : status); q.addBindValue(status.isNull() ? QStringLiteral("") : status);
    if (!q.exec()) { error_=q.lastError().text(); return {}; } return rows(q);
}
QList<QVariantMap> Database::history(int id) {
    QSqlQuery q(db_); q.prepare("SELECT * FROM history WHERE appeal_id=? ORDER BY id"); q.addBindValue(id);
    if (!q.exec()) { error_=q.lastError().text(); return {}; } return rows(q);
}
bool Database::update(int id, const QString &status, const QString &category, const QString &comment) {
    if (!QStringList{"Новое","В работе","Решено","Отклонено"}.contains(status) || !categories().contains(category) || comment.trimmed().isEmpty()) { error_="Выберите статус, категорию и укажите комментарий"; return false; }
    if (!db_.transaction()) { error_=db_.lastError().text(); return false; }
    QSqlQuery q(db_); q.prepare("SELECT created,category FROM appeals WHERE id=?"); q.addBindValue(id);
    if (!q.exec() || !q.next()) { error_="Обращение не найдено"; db_.rollback(); return false; }
    const auto c=route(category); const QString deadline=QDate::fromString(q.value(0).toString(),Qt::ISODate).addDays(c.days).toString(Qt::ISODate);
    q.prepare("UPDATE appeals SET status=?,category=?,department=?,deadline=? WHERE id=?");
    q.addBindValue(status); q.addBindValue(c.category); q.addBindValue(c.department); q.addBindValue(deadline); q.addBindValue(id);
    if (!q.exec()) { error_=q.lastError().text(); db_.rollback(); return false; }
    q.prepare("INSERT INTO history(appeal_id,status,comment) VALUES(?,?,?)"); q.addBindValue(id); q.addBindValue(status); q.addBindValue(comment.trimmed()+" ["+c.category+" → "+c.department+"]");
    if (!q.exec()) { error_=q.lastError().text(); db_.rollback(); return false; }
    if (!db_.commit()) { error_=db_.lastError().text(); db_.rollback(); return false; } return true;
}
