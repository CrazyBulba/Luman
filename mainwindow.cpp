#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "QDebug"
#include "spectraldevices.h"
#include "QList"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    deviceManager = new SpectralDevices;
    connect(ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::cmdSend);
    connect(ui->pushButton, &QPushButton::pressed, this, &MainWindow::cmdSend);

    connect(ui->button_InitLoad, &QPushButton::pressed,this,&MainWindow::loadAll);
    connect(deviceManager,&SpectralDevices::readAllDone, this,  &MainWindow::parseToGUI);

    parseWidgetSignals();
}

void MainWindow::parseWidgetSignals()
{
    const auto widgets = findChildren<QWidget*>();

    for (QWidget* w : widgets) {
        if (!w || w == this)
            continue;

        const QString name = w->objectName();
        if (name.isEmpty())
            continue;

        if (name.startsWith("DM160_")) {
            connectWidget(w, [this](QWidget* widget) {
                collectData_DM160(widget);
            });
        }
        else if (name.startsWith("CCD1_")) {

        }
        else if (name.startsWith("MS7504_")) {

        }
    }
}

void MainWindow::connectWidget(QWidget* w, const WidgetCallback& callback)
{
    if (!w || !callback)
        return;

    if (auto* sp = qobject_cast<QDoubleSpinBox*>(w)) {
        connect(sp, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [w, callback](double){ callback(w); });
    }
    else if (auto* isp = qobject_cast<QSpinBox*>(w)) {
        connect(isp, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [w, callback](int){ callback(w); });
    }
    else if (auto* cb = qobject_cast<QComboBox*>(w)) {
        connect(cb, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [w, callback](int){ callback(w); });
    }
    else if (auto* chk = qobject_cast<QCheckBox*>(w)) {
        connect(chk, &QCheckBox::toggled,
                this, [w, callback](bool){ callback(w); });
    }
    else if (auto* le = qobject_cast<QLineEdit*>(w)) {
        connect(le, &QLineEdit::editingFinished,
                this, [w, callback]{ callback(w); });
    }
}

void MainWindow::collectData_DM160(QWidget* w)
{
    QString objName = w->objectName();

    if (objName.contains("_CurrentWL"))
    {
        //deviceManager->
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::cmdSend()
{
    QString line = ui->lineEdit->text().trimmed();
    if (line.isEmpty())
        return;

    // здесь твой парсер
    dispatchCMD(line);

    ui->lineEdit->clear();
    ui->lineEdit->setFocus();   // чтобы сразу можно было вводить следующую
}

void MainWindow::dispatchCMD(QString line)
{
    if (line.isEmpty())
        return;

    QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    QString cmd = line;

        if (cmd.contains("init"))
        {
            bool status = false;

            if (cmd.contains("DM160"))
            {
                HWND hwndDM160 = reinterpret_cast<HWND>(ui->dock_DM160->winId());
                status = deviceManager->load("DM160", "COM0", hwndDM160);
            }
            else if (cmd.contains("MS7504"))
            {
                HWND hwndMS7504 = reinterpret_cast<HWND>(ui->dock_MS7504->winId());
                status = deviceManager->load("MS7504", "COM0", hwndMS7504);
            }
            qDebug() << "Command Init. Res - " << status;
        }
        else if (cmd.contains("initccd"))
        {
            qDebug() << "Start Camera Init: ";
            bool status = false;
            status = deviceManager->initCCD();
            qDebug() << "Init Camera: " << status;
        }

        else if (cmd.contains("freedevice"))
        {
            deviceManager->freeAllDevices();
        }
        else if (cmd.contains("infodm160"))
        {
            deviceManager->setCurrWL("dm160",1);
        }
        else if (cmd.contains("infoms7504"))
        {
            deviceManager->setCurrWL("ms7504",1);
        }
        else
        {
            qDebug() <<"Unknown command. Try: init or initccd of else";
        }
}

bool MainWindow::loadAll()
{
    //TODO: add error hadler
    bool status = false;
    //========= INIT DETECTOR =========//
    qDebug() << "Start Detector Init.";
    status = deviceManager->initCCD();
    qDebug() << "Result:" << status;

    //========= INIT SPECTRAL DEVICE =========//
    //Handler MainWindow
    qDebug() << "Start init spectral devices." << status;
    HWND hwnd = reinterpret_cast<HWND>(this->winId());
    status = deviceManager->load("DM160", "COM5", hwnd);
    status = deviceManager->load("MS7504", "COM6", hwnd);
    qDebug() << "Result: " << status;

    return status;
}

void MainWindow::on_startButton_clicked()
{

}

void MainWindow::parseToGUI(const QVariantMap &dm160, const QVariantMap &ms7504, const QVariantMap &ccd)
{

}

