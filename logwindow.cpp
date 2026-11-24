#include "logwindow.h"
#include "ui_logwindow.h"

LogWindow::LogWindow(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::LogWindow)
{
    ui->setupUi(this);

    setWindowTitle("Лог");
    setAttribute(Qt::WA_DeleteOnClose, false);

    setWindowFlags(Qt::Window);
}

LogWindow::~LogWindow()
{
    delete ui;
}

void LogWindow::appendStr(const QString &str)
{
    QString a = str;
  ui->plainTextEdit->moveCursor(QTextCursor::End);
  ui->plainTextEdit->insertPlainText(str);

}

void LogWindow::closeEvent(QCloseEvent *event)
{
    hide();
    event->ignore();
}
