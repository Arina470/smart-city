#include "mainwindow.h"
#include "classifier.h"
#include <QtWidgets>
#include <algorithm>
namespace {
QStringList statuses() { return {"Новое","В работе","Решено","Отклонено"}; }
QTableWidget *makeTable() {
    auto *t=new QTableWidget(0,8);
    t->setHorizontalHeaderLabels({"№","Тема","Категория","Отдел","Статус","Создано","Срок до","Адрес"});
    t->setEditTriggers(QAbstractItemView::NoEditTriggers); t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection); t->setAlternatingRowColors(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    t->horizontalHeader()->setStretchLastSection(true); return t;
}
}
MainWindow::MainWindow(Database &db) : db_(db) {
    setWindowTitle("Умный город — система обращений граждан"); resize(1200,800);
    auto *root=new QWidget; auto *layout=new QVBoxLayout(root);
    auto *heading=new QLabel("Умный город"); heading->setStyleSheet("font-size:26px;font-weight:700;"); layout->addWidget(heading);
    layout->addWidget(new QLabel("Учебный прототип • роли доступны без авторизации • данные сохраняются на этом компьютере"));
    auto *tabs=new QTabWidget; layout->addWidget(tabs); setCentralWidget(root);
    auto *r=new QWidget; auto *rl=new QVBoxLayout(r); tabs->addTab(r,"Кабинет жителя");
    auto *identity=new QHBoxLayout; identity->addWidget(new QLabel("Идентификатор жителя:")); author_=new QLineEdit("Житель-1"); author_->setMaxLength(120); identity->addWidget(author_);
    auto *load=new QPushButton("Показать мои обращения"); identity->addWidget(load); rl->addLayout(identity);
    auto *form=new QFormLayout; form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow); auto *title=new QLineEdit; title->setMaxLength(200); auto *address=new QLineEdit; address->setMaxLength(300); auto *description=new QTextEdit; description->setMaximumHeight(100);
    form->addRow("Тема:",title); form->addRow("Адрес проблемы:",address); form->addRow("Описание:",description); rl->addLayout(form);
    auto *hint=new QLabel("Категория и ответственный отдел определяются автоматически по теме и описанию."); hint->setWordWrap(true); rl->addWidget(hint);
    auto preview=[=] { const auto c=classify(title->text()+" "+description->toPlainText()); hint->setText("Категория: "+c.category+" • "+c.department+" • учебный срок: "+QString::number(c.days)+" календарных дней"); };
    connect(title,&QLineEdit::textChanged,this,preview); connect(description,&QTextEdit::textChanged,this,preview);
    auto *submit=new QPushButton("Отправить обращение"); rl->addWidget(submit); rl->addWidget(new QLabel("Мои обращения — двойной щелчок открывает подробности и историю")); resident_=makeTable(); rl->addWidget(resident_);
    connect(load,&QPushButton::clicked,this,[this]{refresh();});
    connect(author_,&QLineEdit::editingFinished,this,[this]{refresh();});
    connect(submit,&QPushButton::clicked,this,[=] {
        if(description->toPlainText().size()>10000) { QMessageBox::warning(this,"Проверка","Описание должно содержать не более 10 000 символов"); return; }
        int id=db_.create(author_->text(),title->text(),description->toPlainText(),address->text());
        if(id<0) { QMessageBox::warning(this,"Ошибка",db_.error()); return; }
        title->clear(); address->clear(); description->clear(); refresh(); QMessageBox::information(this,"Обращение принято","Номер обращения: "+QString::number(id));
    });
    auto *a=new QWidget; auto *al=new QVBoxLayout(a); tabs->addTab(a,"Администрация");
    auto *filters=new QHBoxLayout; search_=new QLineEdit; search_->setPlaceholderText("Поиск: номер, тема, описание или адрес"); filters->addWidget(search_); status_=new QComboBox; status_->addItem("Все статусы",""); for(const auto &s:statuses()) status_->addItem(s,s); filters->addWidget(status_);
    auto *reload=new QPushButton("Обновить"); filters->addWidget(reload); al->addLayout(filters);
    al->addWidget(new QLabel("Двойной щелчок по обращению — обработка, смена категории и история")); admin_=makeTable(); al->addWidget(admin_);
    connect(search_,&QLineEdit::textChanged,this,[this]{refresh();}); connect(status_,&QComboBox::currentIndexChanged,this,[this]{refresh();}); connect(reload,&QPushButton::clicked,this,[this]{refresh();});
    auto *stats=new QWidget; auto *sl=new QVBoxLayout(stats); tabs->addTab(stats,"Аналитика"); analytics_=new QLabel; analytics_->setWordWrap(true); analytics_->setTextFormat(Qt::RichText); analytics_->setAlignment(Qt::AlignTop); sl->addWidget(analytics_); sl->addStretch();
    connect(resident_,&QTableWidget::cellDoubleClicked,this,[this]{showAppeal(resident_,false);}); connect(admin_,&QTableWidget::cellDoubleClicked,this,[this]{showAppeal(admin_,true);});
    auto *capture=menuBar()->addMenu("Файл")->addAction("Сохранить скриншот");
    capture->setShortcut(QKeySequence("Ctrl+Shift+S"));
    capture->setShortcutContext(Qt::ApplicationShortcut);
    connect(capture,&QAction::triggered,this,[this]{
        const QString dir=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)+"/SmartCity";
        QDir().mkpath(dir);
        const QString path=dir+"/smart-city-"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".png";
        QWidget *target=QApplication::activeModalWidget(); if(!target) target=this;
        if(target->grab().save(path)) statusBar()->showMessage("Скриншот сохранён: "+path,10000);
    });
    statusBar()->showMessage("База данных: "+QSqlDatabase::database().databaseName()); refresh();
}
void MainWindow::fill(QTableWidget *table,const QList<QVariantMap> &data) {
    table->setRowCount(data.size()); const QStringList keys={"id","title","category","department","status","created","deadline","address"};
    for(int r=0;r<data.size();++r) for(int c=0;c<keys.size();++c) {
        auto *item=new QTableWidgetItem(data[r].value(keys[c]).toString()); table->setItem(r,c,item);
        const auto state=data[r].value("status").toString();
        if(QDate::fromString(data[r].value("deadline").toString(),Qt::ISODate)<QDate::currentDate() && state!="Решено" && state!="Отклонено") { item->setBackground(QColor("#ffe1df")); item->setForeground(Qt::black); item->setToolTip("Срок решения истёк"); }
    }
}
void MainWindow::refresh() {
    fill(resident_,author_->text().trimmed().isEmpty()?QList<QVariantMap>{}:db_.appeals(author_->text().trimmed()));
    fill(admin_,db_.appeals({},search_->text().trimmed(),status_->currentData().toString()));
    const auto all=db_.appeals(); QMap<QString,int> byCategory,byStatus,byAddress; int overdue=0;
    for(const auto &row:all) {
        ++byCategory[row["category"].toString()]; ++byStatus[row["status"].toString()]; ++byAddress[row["address"].toString()];
        if(row["status"]!="Решено" && row["status"]!="Отклонено" && QDate::fromString(row["deadline"].toString(),Qt::ISODate)<QDate::currentDate()) ++overdue;
    }
    QString html="<h2>Общий поток обращений</h2><p>Всего: <b>"+QString::number(all.size())+"</b> • Просрочено: <b>"+QString::number(overdue)+"</b></p><h3>По статусам</h3>";
    for(const auto &s:statuses()) html+=s+": <b>"+QString::number(byStatus[s])+"</b><br>";
    html+="<h3>По категориям</h3>"; for(const auto &c:categories()) html+=c+": <b>"+QString::number(byCategory[c])+"</b><br>";
    QList<QPair<int,QString>> hotspots; for(auto i=byAddress.cbegin();i!=byAddress.cend();++i) hotspots.append({i.value(),i.key()});
    std::sort(hotspots.begin(),hotspots.end(),[](const auto &x,const auto &y){return x.first>y.first;});
    html+="<h3>Адреса с наибольшим числом обращений</h3>"; for(int i=0;i<qMin(5,int(hotspots.size()));++i) html+=hotspots[i].second.toHtmlEscaped()+": <b>"+QString::number(hotspots[i].first)+"</b><br>";
    analytics_->setText(html);
}
void MainWindow::showAppeal(QTableWidget *table,bool edit) {
    if(table->currentRow()<0) return; int id=table->item(table->currentRow(),0)->text().toInt();
    QVariantMap row; for(const auto &a:db_.appeals()) if(a["id"].toInt()==id) {row=a;break;}
    if(row.isEmpty()) return;
    QDialog dialog(this); dialog.setWindowTitle("Обращение №"+QString::number(id)); dialog.resize(680,620); auto *l=new QVBoxLayout(&dialog);
    auto *details=new QTextBrowser; details->setPlainText("Тема: "+row["title"].toString()+"\nЖитель: "+row["author"].toString()+"\nАдрес: "+row["address"].toString()+"\nОтдел: "+row["department"].toString()+"\nСрок: "+row["deadline"].toString()+"\n\n"+row["description"].toString()); l->addWidget(details);
    l->addWidget(new QLabel("История обработки:")); auto *history=new QTextBrowser; QString log;
    for(const auto &h:db_.history(id)) log+=h["time"].toString()+" — "+h["status"].toString()+"\n"+h["comment"].toString()+"\n\n"; history->setPlainText(log); l->addWidget(history);
    auto *buttons=new QDialogButtonBox(QDialogButtonBox::Close); connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
    if(edit) {
        auto *form=new QFormLayout; auto *state=new QComboBox; state->addItems(statuses()); state->setCurrentText(row["status"].toString()); auto *category=new QComboBox; category->addItems(categories()); category->setCurrentText(row["category"].toString()); auto *comment=new QLineEdit; comment->setMaxLength(2000);
        form->addRow("Статус:",state); form->addRow("Категория:",category); form->addRow("Комментарий (обязательно):",comment); l->addLayout(form);
        auto *save=buttons->addButton("Сохранить",QDialogButtonBox::AcceptRole);
        connect(save,&QPushButton::clicked,&dialog,[&,state,category,comment]{if(!db_.update(id,state->currentText(),category->currentText(),comment->text())) {QMessageBox::warning(&dialog,"Ошибка",db_.error());return;} dialog.accept();refresh();});
    }
    l->addWidget(buttons); dialog.exec();
}
