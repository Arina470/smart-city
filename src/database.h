#pragma once
#include <QSqlDatabase>
#include <QVariantMap>
#include <QList>
class Database {
public:
    bool open(const QString &path);
    QString error() const { return error_; }
    int create(const QString &author, const QString &title, const QString &description, const QString &address);
    QList<QVariantMap> appeals(const QString &author = {}, const QString &search = {}, const QString &status = {});
    QList<QVariantMap> history(int id);
    bool update(int id, const QString &status, const QString &category, const QString &comment);
private:
    QSqlDatabase db_;
    QString error_;
};
