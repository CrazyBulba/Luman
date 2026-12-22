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
    if (str.isEmpty())
        return;

    // appendPlainText adds the text + newline and scrolls to the end
    ui->plainTextEdit->appendPlainText(str);
}

void LogWindow::closeEvent(QCloseEvent *event)
{
    hide();
    event->ignore();
}
