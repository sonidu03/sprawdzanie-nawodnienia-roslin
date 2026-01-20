#include "dodawanie.h"
#include "ui_dodawanie.h"
#include "mainwindow.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>

Dodawanie::Dodawanie(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dodawanie)
{
    ui->setupUi(this);
}

Dodawanie::~Dodawanie() {
    delete ui;
}

void Dodawanie::on_pushButton_zapisz_clicked() {
    QString nazwa = ui->lineEdit_nazwa->text();
    int moist = ui->spinBox_moist->value();

    if(nazwa.isEmpty()) {
        QMessageBox::warning(this, "Blad", "Wpisz nazwe!");
        return;
    }

    QSqlQuery query;
    query.prepare("INSERT INTO rosliny (nazwa, moist) VALUES (:n, :m)");
    query.bindValue(":n", nazwa);
    query.bindValue(":m", moist);

    if(query.exec()) {
        QMessageBox::information(this, "Sukces", "Dodano nowa rosline.");
        MainWindow *main = qobject_cast<MainWindow*>(parentWidget());
        if(main) main->updateList();
        this->close();
    } else {
        QMessageBox::critical(this, "Blad", query.lastError().text());
    }
}
