#include "database.h"
#include "classifier.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QSqlQuery>
#include <iostream>
int main(int argc,char **argv) {
    QCoreApplication app(argc,argv); int failures=0;
    auto check=[&](bool ok,const char *name){if(!ok){std::cerr<<"FAIL: "<<name<<'\n';++failures;}};
    check(classify("Яма на дороге").category=="Дороги","roads");
    check(classify("Не горит фонарь").department=="Служба городского освещения","lighting");
    check(classify("Мусор и контейнер").days==3,"waste deadline");
    check(classify("Неизвестная проблема").category=="Прочее","fallback");
    check(classify("ВОДА В ПОДЪЁЗДЕ").category=="ЖКХ","case and yo");
    QTemporaryDir dir; QString path=dir.filePath("test.sqlite"); Database db; check(db.open(path),"open");
    check(db.create("","x","x","x")==-1,"validation");
    int id=db.create("Житель-1","Яма","Разбит асфальт","Улица 1"); check(id>0,"create");
    check(db.appeals("Житель-2").isEmpty(),"resident filter");
    check(db.appeals("Житель-1").size()==1,"resident list");
    check(db.appeals({},QString::number(id)).size()==1,"id search");
    check(db.appeals({},"асфальт").size()==1,"description search");
    check(!db.update(id,"Решено","Дороги"," "),"comment required");
    check(!db.update(999,"Решено","Дороги","Готово"),"missing id");
    check(db.update(id,"В работе","Освещение","Уточнена категория"),"update");
    const auto row=db.appeals({}, {},"В работе"); check(row.size()==1 && row[0]["department"]=="Служба городского освещения","routing update");
    check(db.history(id).size()==2,"audit history");
    check(db.update(id,"Решено","Освещение","Фонарь восстановлен"),"resolved");
    QSqlDatabase::database().close(); check(QSqlDatabase::database().open(),"reopen"); check(db.appeals().size()==1,"persistence");
    return failures?1:0;
}
