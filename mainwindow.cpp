#include "mainwindow.h"
#include "devicestate.h"
#include "ui_mainwindow.h"
#include "QDebug"
#include "spectraldevices.h"
#include "QList"
#include "logwindow.h"

#define log(msg) appendLog(QString(msg))

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    deviceManager = new SpectralDevices;
    deviceState = new DeviceState;

    connect(deviceManager,&SpectralDevices::writeToLog,this,&MainWindow::appendLog);
    connect(ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::cmdSend);
    connect(ui->pushButton, &QPushButton::pressed, this, &MainWindow::cmdSend);

    connect(ui->button_InitLoad, &QPushButton::pressed,this,&MainWindow::loadAll);


    connect(ui->actionLog_window,&QAction::triggered,this, &MainWindow::showLogWindow);


    m_logWindow = new LogWindow;

    parseWidgetSignals();


    //viewer
    spectrumView = new SpectrumView(this);
    ui->spectrViewer->addWidget(spectrumView);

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

        if (name.startsWith("DM_") || name.startsWith("CCD1_") || name.startsWith("MS_"))
        {
            connectWidget(w);
        }
    }
}

void MainWindow::connectWidget(QWidget* w)
{
    if (!w)
        return;

    if (auto* sp = qobject_cast<QDoubleSpinBox*>(w)) {
        connect(sp,
                QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this,
                [this, w](double) {
                    onWidgetChanged(w);
                });
    }
    else if (auto* sp = qobject_cast<QSpinBox*>(w)) {
        connect(sp,
                QOverload<int>::of(&QSpinBox::valueChanged),
                this,
                [this, w](int) {
                    onWidgetChanged(w);
                });
    }
    else if (auto* cb = qobject_cast<QComboBox*>(w)) {
        connect(cb,
                QOverload<int>::of(&QComboBox::currentIndexChanged),
                this,
                [this, w](int) {
                    onWidgetChanged(w);
                });
    }

    else if (auto* chk = qobject_cast<QCheckBox*>(w)) {
        connect(chk, &QCheckBox::toggled,
                this, [this, w](bool) {
                    onWidgetChanged(w);
                });
    }
    else if (auto* le = qobject_cast<QLineEdit*>(w)) {
        connect(le, &QLineEdit::editingFinished,
                this, [this, w]() {
                    onWidgetChanged(w);
                });
    }
}



void MainWindow::onWidgetChanged(QWidget* w)
{
    if (!w)
        return;

    const QString name = w->objectName();

    if (name.startsWith("DM_"))
    {
        collectData_DM160(w);
    }
    else if (name.startsWith("CCD1_"))
    {
        collectData_CCD1(w);
    }
    else if (name.startsWith("MS_"))
    {
        collectData_MS7504(w);
    }
}

void MainWindow::collectData_DM160(QWidget* w)
{
    QString objName = w->objectName();

    if (objName.contains("_CurrentWL"))
    {
        //deviceManager.
    }
}
void MainWindow::collectData_MS7504(QWidget* w)
{
    QString objName = w->objectName();

    if (objName.contains("_CurrentWL"))
    {
        //deviceManager->
    }
}
void MainWindow::collectData_CCD1(QWidget* w)
{
    QString objName = w->objectName();

    if (objName.contains("_CurrentWL"))
    {
        //deviceManager->
    }
}

MainWindow::~MainWindow()
{
    qDebug() << "destructor!";
    delete m_logWindow;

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
    log(" >> ");
    log(line);
    QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    QString cmd = line;
//        if (cmd.contains("init "))
//        {
//            bool status = false;

//            if (cmd.contains("DM160"))
//            {
//                HWND hwndDM160 = reinterpret_cast<HWND>(ui->dock_DM160->winId());
//                status = deviceManager->load("DM160", "COM0", hwndDM160);

//            }
//            else if (cmd.contains("MS7504"))
//            {
//                HWND hwndMS7504 = reinterpret_cast<HWND>(ui->dock_MS7504->winId());
//                status = deviceManager->load("MS7504", "COM0", hwndMS7504);
//            }
//            log(QString("\n init: ") + (status ? "true" : "false"));

//        }
         if (cmd.contains("initccd"))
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
        else if (cmd.contains("show"))
        {
            deviceManager->showWindow();
        }
        else if (cmd.contains("ccdframe"))
         {
             deviceManager->readFrame();


             QVector<double> x(1024), y(1024);
                 for (int i = 0; i < 1024; ++i) {
                     x[i] = i + 1;                      // пиксели 1…1024
                     y[i] = static_cast<double>(deviceManager->ccdBuffer[i]);
                 }

                 spectrumView->setLayer("Live", x, y);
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

void MainWindow::appendLog(const QString &str)
{
    m_logWindow->appendStr(str);
}

void MainWindow::showLogWindow()
{

        m_logWindow->show();
        m_logWindow->raise();
        m_logWindow->activateWindow();

}

void MainWindow::closeEvent(QCloseEvent *event)
{
    delete m_logWindow;          // принудительно уничтожаем лог
    m_logWindow = nullptr;

    event->accept();             // разрешаем закрытие главного окна
}
