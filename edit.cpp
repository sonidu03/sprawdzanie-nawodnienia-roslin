#include "edit.h"
#include "ui_edit.h"
#include "mainwindow.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>

edit::edit(QString id, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::edit)
{
    ui->setupUi(this);
    this->roslinaID = id;

    QSqlQuery query;
    query.prepare("SELECT nazwa, moist FROM rosliny WHERE id = :id");
    query.bindValue(":id", id);

    if(query.exec() && query.next()) {
        ui->lineEdit_nazwa->setText(query.value(0).toString());
        ui->spinBox_moist->setValue(query.value(1).toInt());
    }
}

edit::~edit() {
    delete ui;
}

void edit::on_pushButton_zapisz_clicked() {
    QString nazwa = ui->lineEdit_nazwa->text();
    int moist = ui->spinBox_moist->value();

    QSqlQuery query;
    query.prepare("UPDATE rosliny SET nazwa = :n, moist = :m WHERE id = :id");
    query.bindValue(":n", nazwa);
    query.bindValue(":m", moist);
    query.bindValue(":id", this->roslinaID);

    if(query.exec()) {
        QMessageBox::information(this, "Sukces", "Zaktualizowano dane");
        MainWindow *main = qobject_cast<MainWindow*>(parentWidget());
        if(main) main->updateList();
        this->close();
    } else {
        QMessageBox::critical(this, "Blad bazy", query.lastError().text());
    }
}
