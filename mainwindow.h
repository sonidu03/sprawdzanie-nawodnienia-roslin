#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QSqlDatabase>
#include "dodawanie.h"
#include "edit.h"


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void updateList();

private slots:
    void on_pushButton_pomiar_clicked();
    void on_comboBox_currentIndexChanged(int index);
    void on_pushButton_clicked();
    void on_pushButton_2_clicked();
    void on_pushButton_update_clicked();
    void on_pushButton_edit_clicked();
    void on_pushButton_delete_clicked();

private:
    Ui::MainWindow *ui;
    Dodawanie *dodawanie;
    edit *edycja;
    QSerialPort *arduino;
    QSqlDatabase db;

};
#endif
