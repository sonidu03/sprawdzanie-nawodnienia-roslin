#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDebug>
#include <QSqlError>
#include <QSqlQuery>
#include <QMessageBox>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QTimer>
#include <QDir>
#include <QStandardPaths>


static QString globalDataBuffer = "";

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    // inicjalizacja interfejsu uzytkownika
    ui->setupUi(this);
    qDebug() << "inicjalizacja programu rozpoczeta: " << QDateTime::currentDateTime().toString();

    //port
    // tworzymy obiekt i ustawiamy parametry jeden po drugim
    arduino = new QSerialPort(this);
    arduino->setPortName("COM5");
    arduino->setBaudRate(QSerialPort::Baud9600);
    arduino->setDataBits(QSerialPort::Data8);
    arduino->setParity(QSerialPort::NoParity);
    arduino->setStopBits(QSerialPort::OneStop);
    arduino->setFlowControl(QSerialPort::NoFlowControl);

    // proba otwarcia polaczenia z obsluga bledow
    if(arduino->open(QIODevice::ReadWrite)) {
        qDebug() << "polaczono z urzadzeniem na porcie COM5";
        ui->statusbar->showMessage("Status: Polaczono z Arduino", 5000);
    } else {
        qDebug() << "krytyczny blad portu: " << arduino->errorString();
        QMessageBox::critical(this, "Blad sprzetu", "Nie znaleziono Arduino na COM5!");
    }

    // obsluga dnaych
    connect(arduino, &QSerialPort::readyRead, this, [this](){
        // czytamy biezacy fragment danych z bufora systemowego
        QByteArray rawData = arduino->readAll();
        QString incomingString = QString::fromUtf8(rawData);

        // doklejamy do naszego glownego magazynu danych
        globalDataBuffer.append(incomingString);

        // sprawdzamy czy w magazynie jest juz pelna linia zakończona \n
        if(globalDataBuffer.contains('\n')) {
            QString finalMeasurement = globalDataBuffer.trimmed();
            globalDataBuffer.clear(); // czyscimy magazyn na nowe dane

            if(!finalMeasurement.isEmpty()) {
                // aktualizacja interfejsu
                ui->label_wynik->setText(finalMeasurement);

                // konwersja na liczby do analizy
                int currentMoist = finalMeasurement.toInt();
                QString targetText = ui->label_goalMoistLevel->text();
                int targetMoist = targetText.toInt();
                int errorMargin = 5;

                //plik csv
                QFile logFile("historia_pomiarow.csv");
                if(logFile.open(QIODevice::Append | QIODevice::Text)) {
                    QTextStream stream(&logFile);
                    QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd;hh:mm:ss");
                    stream << ts << ";" << ui->comboBox->currentText() << ";" << currentMoist << "\n";
                    logFile.close();
                }

                //powiadomienia
                if(currentMoist < (targetMoist - errorMargin)) {
                    QString msg = "Uwaga! Roslina ma za sucho. Poziom: " + QString::number(currentMoist) + "%";
                    QMessageBox::warning(this, "Niski poziom wilgotnosci", msg);
                }
                else if(currentMoist > (targetMoist + errorMargin)) {
                    QString msg = "Uwaga! Roslina ma za mokro. Poziom: " + QString::number(currentMoist) + "%";
                    QMessageBox::critical(this, "Wysoki poziom wilgotnosci", msg);
                }
                else {
                    QMessageBox::information(this, "Status OK", "Wilgotnosc jest na idealnym poziomie.");
                }
            }
        }
    });

    // baza danych
    db = QSqlDatabase::addDatabase("QSQLITE");
    QString databasePath = QCoreApplication::applicationDirPath() + "/bazadanych.db";
    db.setDatabaseName(databasePath);

    qDebug() << "proba otwarcia bazy pod sciezka: " << databasePath;

    if(!db.open()) {
        QString dbError = db.lastError().text();
        qDebug() << "blad bazy danych: " << dbError;
        ui->statusbar->showMessage("Blad bazy danych!", 0);
    } else {
        qDebug() << "baza danych zostala pomyslnie zainicjalizowana";
        updateList(); // wczytujemy dane do combo na starcie
    }
}

MainWindow::~MainWindow() {
    // bezpieczne zamykanie portu szeregowego
    if(arduino->isOpen()) {
        qDebug() << "zamykanie polaczenia z portem przed wyjsciem...";
        arduino->close();
    }
    // zwolnienie pamieci interfejsu
    delete ui;
}

// funkcja do odswiezania listy roslin w comboboxie
void MainWindow::updateList() {
    // czyscimy stare wpisy przed zaladowaniem nowych
    ui->comboBox->clear();

    QSqlQuery query("SELECT id, nazwa FROM rosliny", db);
    int count = 0;

    while(query.next()) {
        QString plantName = query.value(1).toString();
        QVariant plantId = query.value(0);

        // dodajemy element i chowamy ID pod spodem
        ui->comboBox->addItem(plantName, plantId);
        count++;
    }
    qDebug() << "zaladowano " << count << " roslin do listy";
}

// automatyczna reakcja na zmiane rosliny w menu
void MainWindow::on_comboBox_currentIndexChanged(int index) {
    if(index < 0) return; // zabezpieczenie przed pustym indeksem

    QString currentPlant = ui->comboBox->currentText();
    qDebug() << "uzytkownik wybral roslina: " << currentPlant;

    QSqlQuery checkQuery(db);
    checkQuery.prepare("SELECT moist FROM rosliny WHERE nazwa = :pname");
    checkQuery.bindValue(":pname", currentPlant);

    if(checkQuery.exec()) {
        if(checkQuery.next()) {
            QString moistVal = checkQuery.value(0).toString();
            ui->label_goalMoistLevel->setText(moistVal);
            ui->label_display_plant->setText(currentPlant);
            qDebug() << "ustawiono docelowa wilgotnosc na: " << moistVal;
        }
    } else {
        qDebug() << "blad zapytania o wilgotnosc: " << checkQuery.lastError().text();
    }
}

// wyslanie zadania pomiaru do arduino
void MainWindow::on_pushButton_pomiar_clicked() {
    if(arduino->isOpen()) {
        // zabezpieczenie przed wielokrotnym klikaniem
        ui->pushButton_pomiar->setEnabled(false);
        ui->pushButton_pomiar->setText("Czekaj...");

        qDebug() << "wysylanie rozkazu pomiaru 'A' do arduino...";
        arduino->write("A");

        // przycisk wroci do zycia po 2 sekundach
        QTimer::singleShot(2000, this, [this](){
            ui->pushButton_pomiar->setEnabled(true);
            ui->pushButton_pomiar->setText("Wykonaj Pomiar");
        });
    } else {
        QMessageBox::critical(this, "Blad", "Port COM jest zamkniety!");
    }
}

// przycisk odswiezajacy liste z bazy
void MainWindow::on_pushButton_update_clicked() {
    qDebug() << "reczne odswiezanie listy roslin...";
    updateList();
}

// przycisk zamkniecia aplikacji
void MainWindow::on_pushButton_clicked() {
    qDebug() << "zamykanie aplikacji przez uzytkownika";
    this->close();
}

// wywolanie okna dodawania nowej pozycji
void MainWindow::on_pushButton_2_clicked() {
    qDebug() << "otwieranie formularza dodawania nowej rosliny";
    dodawanie = new Dodawanie(this);
    dodawanie->show();
}

// wywolanie okna edycji istniejacej pozycji
void MainWindow::on_pushButton_edit_clicked() {
    QString nameToEdit = ui->comboBox->currentText();
    QSqlQuery editQuery(db);

    // szukanie id na podstawie nazwy
    editQuery.prepare("SELECT id FROM rosliny WHERE nazwa = :n");
    editQuery.bindValue(":n", nameToEdit);

    if(editQuery.exec() && editQuery.next()) {
        QString finalId = editQuery.value(0).toString();
        qDebug() << "uruchamianie edycji dla ID: " << finalId;
        edycja = new edit(finalId, this);
        edycja->show();
    }
}

// funkcja usuwania z potwierdzeniem
void MainWindow::on_pushButton_delete_clicked() {
    int targetId = ui->comboBox->currentData().toInt();
    QString targetName = ui->comboBox->currentText();

    if(targetId > 0) {
        // tworzenie pytania
        QString questionText = "Czy na pewno chcesz bezpowrotnie usunac roslina: " + targetName + "?";
        QMessageBox::StandardButton confirmation;
        confirmation = QMessageBox::question(this, "Potwierdz usuniecie", questionText, QMessageBox::Yes|QMessageBox::No);

        if (confirmation == QMessageBox::Yes) {
            QSqlQuery deleteQuery;
            deleteQuery.prepare("DELETE FROM rosliny WHERE id = :id_del");
            deleteQuery.bindValue(":id_del", targetId);

            if(deleteQuery.exec()) {
                qDebug() << "pomyslnie usunieto ID: " << targetId;
                updateList();
            } else {
                qDebug() << "blad podczas usuwania: " << deleteQuery.lastError().text();
            }
        }
    } else {
        QMessageBox::warning(this, "Uwaga", "Nie wybrano zadnej rosliny do usuniecia.");
    }
}
