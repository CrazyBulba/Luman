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
    m_logWindow = new LogWindow;

    deviceManager->setDeviceSettings(deviceState);

    connect(deviceManager,&SpectralDevices::writeToLog,this,&MainWindow::appendLog);
    connect(ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::cmdSend);
    connect(ui->pushButton, &QPushButton::pressed, this, &MainWindow::cmdSend);

    connect(ui->actionLog_window,&QAction::triggered,this, &MainWindow::showLogWindow);
    connect(ui->ACTION_READDEV, &QAction::triggered, this, &MainWindow::readAll);

    connect(deviceState, &DeviceState::deviceChanged, this, &MainWindow::onDeviceStateChanged);

    parseWidgetSignals();


    // Viewer
    spectrumView = new SpectrumView(this);
    ui->spectrViewer->addWidget(spectrumView);

    // GUI
    if (auto *view = qobject_cast<QListView*>(ui->DM_CFG_FLTR->view()))
            view->setRowHidden(0, true);
    ui->DM_CFG_FLTR->setCurrentIndex(1);

}

MainWindow::~MainWindow()
{
    delete deviceManager;
    deviceManager = nullptr;
    delete deviceState;
    deviceState = nullptr;
    delete m_logWindow;
    m_logWindow = nullptr;
    delete ui;
    ui = nullptr;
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

        if (name.contains("_CFG"))
        {
            connectWidget(w);
        }
        if (name.contains("_ACTION"))
        {
            if (name.contains("_SetAll"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::setAll_clicked);
            if (name.contains("_Init"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::init_clicked);
            if (name.contains("_Read"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::read_clicked);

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
    else if (auto* btn = qobject_cast<QPushButton*>(w)) {
        if (btn->isCheckable()) {
            connect(btn, &QPushButton::toggled, this, [this, w](bool) {
                onWidgetChanged(w);
            });
        }
    }
}

void MainWindow::onWidgetChanged(QWidget* w)
{
    if (!w || !deviceState)
        return;

    const QString name = w->objectName();
    const int sep = name.indexOf("_CFG_");
    if (sep <= 0)
        return;

    const QString prefix = name.left(sep);
    const QString key = name.mid(sep + 5);

    QString device;
    if (prefix == "DM")
        device = "DM160";
    else if (prefix == "MS")
        device = "MS7504";
    else if (prefix == "CCD1")
        device = "HS101";
    else
        return;

    const QVariant value = widgetValue(w);
    if (value.isValid())
        deviceState->setValue(device, key, value);
}

QVariant MainWindow::widgetValue(QWidget* w)
{
    if (auto* sp = qobject_cast<QDoubleSpinBox*>(w))
        return sp->value();
    if (auto* isp = qobject_cast<QSpinBox*>(w))
        return isp->value();
    if (auto* cb = qobject_cast<QComboBox*>(w))
        return cb->currentIndex();
    if (auto* chk = qobject_cast<QCheckBox*>(w))
        return chk->isChecked();
    if (auto* le = qobject_cast<QLineEdit*>(w))
        return le->text();
    if (auto* pb = qobject_cast<QPushButton*>(w))
        return pb->isChecked();
    return {};
}

void MainWindow::cmdSend()
{
    QString line = ui->lineEdit->text().trimmed();
    if (line.isEmpty())
        return;

    dispatchCMD(line);

    ui->lineEdit->clear();
    ui->lineEdit->setFocus();
}

void MainWindow::dispatchCMD(QString line)
{
    if (line.isEmpty())
        return;
    log(" >> ");
    log(line);
    QStringList parts = line.split(' ', Qt::SkipEmptyParts);
    QString cmd = line;
        if (cmd.contains("init "))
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
            log(QString("\n init: ") + (status ? "true" : "false"));

        }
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

void MainWindow::readAll()
{
    if (!deviceManager) return;
    deviceManager->readAllDevices();
}

void MainWindow::onDeviceStateChanged(const QString& deviceName, const QVariantMap& settings)
{
    if (!ui) return;

    QString prefix;
    if (deviceName == "DM160")      prefix = "DM_CFG_";
    else if (deviceName == "MS7504") prefix = "MS_CFG_";
    else if (deviceName == "HS101")  prefix = "CCD1_CFG_";
    else return;

    for (auto it = settings.constBegin(); it != settings.constEnd(); ++it) {
        const QString objName = prefix + it.key();
        QWidget* w = findChild<QWidget*>(objName);
        if (!w) continue;

        w->blockSignals(true);
        if (auto* sp = qobject_cast<QDoubleSpinBox*>(w))
            sp->setValue(it.value().toDouble());
        else if (auto* isp = qobject_cast<QSpinBox*>(w))
            isp->setValue(it.value().toInt());
        else if (auto* cb = qobject_cast<QComboBox*>(w))
            cb->setCurrentIndex(it.value().toInt());
        else if (auto* chk = qobject_cast<QCheckBox*>(w))
            chk->setChecked(it.value().toBool());
        else if (auto* le = qobject_cast<QLineEdit*>(w))
            le->setText(it.value().toString());
        else if (auto* pb = qobject_cast<QPushButton*>(w))
            if (pb->isCheckable())
                pb->setChecked(it.value().toBool());
        w->blockSignals(false);
    }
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

void MainWindow::setAll_clicked()
{
    auto* w = qobject_cast<QPushButton*>(sender());
    if (!w || !deviceManager)
        return;

    const QString prefix = w->objectName().section('_', 0, 0);
    QString deviceName;
    if (prefix == "DM")
        deviceName = "DM160";
    else if (prefix == "MS")
        deviceName = "MS7504";
    else if (prefix == "CCD1")
        deviceName = "HS101";
    else
        return;

    deviceManager->setAll(deviceName);
}

void MainWindow::init_clicked()
{
    auto* w = qobject_cast<QPushButton*>(sender());
    if (!w || !deviceManager)
        return;

    const QString prefix = w->objectName().section('_', 0, 0);
    if (prefix == "DM")
    {
        HWND hwnd = reinterpret_cast<HWND>(this->winId());
        deviceManager->load("DM160", "COM5", hwnd);
    }
    else if (prefix == "MS")
    {
        HWND hwnd = reinterpret_cast<HWND>(this->winId());
        deviceManager->load("MS7504", "COM6", hwnd);
    }
    else if (prefix == "CCD1")
        deviceManager->initCCD();
    else
        return;
}

void MainWindow::read_clicked()
{
    auto* w = qobject_cast<QPushButton*>(sender());
    if (!w || !deviceManager)
        return;

    const QString prefix = w->objectName().section('_', 0, 0);
    QString deviceName;
    if (prefix == "DM")
        deviceName = "DM160";
    else if (prefix == "MS")
        deviceName = "MS7504";
    else if (prefix == "CCD1")
        deviceName = "HS101";
    else
        return;

    deviceManager->read(deviceName);
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    delete m_logWindow;          // принудительно уничтожаем лог
    m_logWindow = nullptr;
    event->accept();             // разрешаем закрытие главного окна
}
