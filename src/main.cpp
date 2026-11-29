#include "mainwindow.h"
#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include <QMessageBox>
#include <QCommandLineParser>
int main(int argc,char **argv) {
    QApplication app(argc,argv); app.setOrganizationName("StudyProjects"); app.setApplicationName("SmartCity");
    QCommandLineParser parser; parser.setApplicationDescription("Учебная система обращений граждан"); parser.addHelpOption(); parser.addOption({"database","Путь к файлу SQLite","path"}); parser.process(app);
    QString path=parser.value("database");
    if(path.isEmpty()) { const QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); if(!QDir().mkpath(dir)) {QMessageBox::critical(nullptr,"Ошибка","Не удалось создать папку данных");return 1;} path=dir+"/appeals.sqlite"; }
    Database db; if(!db.open(path)) {QMessageBox::critical(nullptr,"Ошибка базы данных",db.error());return 1;}
    MainWindow window(db); window.show(); return app.exec();
}
