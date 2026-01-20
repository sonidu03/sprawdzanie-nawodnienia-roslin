#ifndef EDIT_H
#define EDIT_H

#include <QDialog>

namespace Ui { class edit; }

class edit : public QDialog
{
    Q_OBJECT

public:
    explicit edit(QString id, QWidget *parent = nullptr);
    ~edit();

private slots:
    void on_pushButton_zapisz_clicked();

private:
    Ui::edit *ui;
    QString roslinaID;
};

#endif
