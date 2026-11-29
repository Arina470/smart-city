#pragma once
#include <QMainWindow>
#include "database.h"
class QLineEdit; class QTableWidget; class QComboBox; class QLabel;
class MainWindow : public QMainWindow {
public:
    explicit MainWindow(Database &db);
private:
    Database &db_;
    QLineEdit *author_, *search_;
    QTableWidget *resident_, *admin_;
    QComboBox *status_;
    QLabel *analytics_;
    void refresh();
    void showAppeal(QTableWidget *table, bool edit);
    void fill(QTableWidget *table, const QList<QVariantMap> &data);
};
