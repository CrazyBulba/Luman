#include "mainwindow.h"
#include "devicestate.h"
#include "ui_mainwindow.h"
#include "QDebug"
#include "spectraldevices.h"
#include "QList"
#include "logwindow.h"
#include "hardwareconfig.h"
#include "devicecommand.h"
#include "guiutils.h"
#include "paramconv.h"

#include <QCoreApplication>
#include <QDir>
#include <QLabel>
#include <QMessageBox>
#include <QThread>

#define log(msg) appendLog(QString(msg))

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    qRegisterMetaType<ScanParams>("ScanParams");
    deviceManager = new SpectralDevices;
    deviceState = new DeviceState;
    m_logWindow = new LogWindow(this);

    deviceManager->setDeviceSettings(deviceState);
    deviceManager->startThreads();

    connect(deviceManager,&SpectralDevices::writeToLog,this,&MainWindow::appendLog);
    connect(deviceManager,&SpectralDevices::deviceHung,this,&MainWindow::onDeviceHung);
    connect(deviceManager,&SpectralDevices::telemetry,this,&MainWindow::onTelemetry);
    connect(deviceManager,&SpectralDevices::deviceStatusChanged,this,&MainWindow::onDeviceStatusChanged);
    connect(deviceManager, &SpectralDevices::frameReady, this, [this](const QVector<quint16>& buf) {
        QVector<double> x(buf.size()), y(buf.size());
        for (int i = 0; i < buf.size(); ++i) {
            x[i] = i + 1;
            y[i] = buf[i];
        }
        if (spectrumView)
            spectrumView->setLayer("Live", x, y);
    });

    m_measThread = new QThread(this);
    m_measEngine = new MeasEngine(deviceManager);
    m_measEngine->moveToThread(m_measThread);
    connect(m_measEngine, &MeasEngine::started,     this, &MainWindow::onScanStarted);
    connect(m_measEngine, &MeasEngine::finished,    this, &MainWindow::onScanStopped);
    connect(m_measEngine, &MeasEngine::aborted,     this, &MainWindow::onScanStopped);
    connect(m_measEngine, &MeasEngine::spectrumFrameReady, this, &MainWindow::onSpectrumFrameReady);
    connect(m_measEngine, &MeasEngine::singleFrameReady, this, &MainWindow::onSingleFrameReady);
    connect(m_measEngine, &MeasEngine::logMessage,  this, &MainWindow::appendLog);
    connect(m_measEngine, &MeasEngine::progress, this, [this](int current, int total) {
        statusBar()->showMessage(QStringLiteral("Panorama %1 / %2").arg(current).arg(total));
    });
    connect(m_measEngine, &MeasEngine::error, this, [this](const QString& message) {
        appendLog(QStringLiteral("ERROR: %1").arg(message));
        statusBar()->showMessage(message);
        onScanStopped();
    });
    m_measThread->start();

    connect(ui->lineEdit, &QLineEdit::returnPressed, this, &MainWindow::cmdSend);
    connect(ui->pushButton, &QPushButton::pressed, this, &MainWindow::cmdSend);

    connect(ui->actionLog_window,&QAction::triggered,this, &MainWindow::showLogWindow);
    connect(ui->ACTION_READDEV, &QAction::triggered, this, &MainWindow::readAll);

    connect(deviceState, &DeviceState::deviceChanged, this, &MainWindow::onDeviceStateChanged);

    // Load hardware configuration (positions of filters, gratings, mirrors)
    const QString hwPath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("hardware.ini"));
    const bool hwOk = HardwareConfig::instance().load(hwPath);

    if (!hwOk) {
        appendLog(QStringLiteral("ERROR: %1").arg(HardwareConfig::instance().errorString()));
        QMessageBox::critical(this, QStringLiteral("Hardware configuration"),
                              QStringLiteral("Cannot load hardware configuration:\n%1\n\nInstrument controls are disabled.")
                              .arg(HardwareConfig::instance().errorString()));
        blockInstrumentInterface();
    } else {
        appendLog(QStringLiteral("Hardware config loaded: %1").arg(hwPath));
        applyHardwareConfigToWidgets();
    }

    parseWidgetSignals();

    // Viewer
    spectrumView = new SpectrumView(this);
    ui->VWR_spectrumContainer->addWidget(spectrumView);

    // Comboboxes are already filled with 0-based items from HardwareConfig.
    // First item (index 0) corresponds to device position 1.

    updateScanControls();
}

void MainWindow::blockInstrumentInterface()
{
    // Disable device docks and related controls so user cannot send commands
    if (ui->dock_DM160)
        ui->dock_DM160->setEnabled(false);
    if (ui->dock_MS7504)
        ui->dock_MS7504->setEnabled(false);

    // Also disable any CCD dock if present (name may vary)
    if (auto* ccdDock = findChild<QDockWidget*>(QStringLiteral("dock_CCD")))
        ccdDock->setEnabled(false);
    if (auto* ccdDock = findChild<QDockWidget*>(QStringLiteral("dock_HS101")))
        ccdDock->setEnabled(false);

    appendLog(QStringLiteral("Instrument interface blocked (no valid hardware.ini)"));
}

void MainWindow::applyHardwareConfigToWidgets()
{
    auto& hw = HardwareConfig::instance();

    auto fillCombo = [](QComboBox* cb, const QStringList& items) {
        if (!cb || items.isEmpty())
            return;
        cb->clear();
        cb->addItems(items);
        cb->setCurrentIndex(0);
    };

    // DM160
    fillCombo(ui->DM_CFG_GR,   hw.gratings(QStringLiteral("DM160")));
    fillCombo(ui->DM_CFG_FLTR, hw.filters(QStringLiteral("DM160")));

    // MS7504
    fillCombo(ui->MS_CFG_GR, hw.gratings(QStringLiteral("MS7504")));

    fillCombo(ui->MS_CFG_FLTR,    hw.filters(QStringLiteral("MS7504")));
    fillCombo(ui->MS_CFG_CURREXIT, hw.exitMirrors(QStringLiteral("MS7504")));
}

MainWindow::~MainWindow()
{
    if (m_measEngine)
        m_measEngine->requestAbort();
    if (m_measThread) {
        m_measThread->quit();
        m_measThread->wait();
    }
    delete m_measEngine;
    m_measEngine = nullptr;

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
            if (name.contains("_SETALL"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::setAll_clicked);
            if (name.contains("_INIT"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::init_clicked);
            if (name.contains("_READ"))
                connect(qobject_cast<QPushButton*>(w), &QPushButton::clicked, this, &MainWindow::read_clicked);
        }
    }
}

void MainWindow::connectWidget(QWidget* w)
{
    if (!w)
        return;

    if (auto* sp = qobject_cast<QDoubleSpinBox*>(w)) {
        connect(sp, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
                this, [this, w](double) { onWidgetChanged(w); });
    }
    else if (auto* sp = qobject_cast<QSpinBox*>(w)) {
        connect(sp, QOverload<int>::of(&QSpinBox::valueChanged),
                this, [this, w](int) { onWidgetChanged(w); });
    }
    else if (auto* cb = qobject_cast<QComboBox*>(w)) {
        connect(cb, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this, w](int) { onWidgetChanged(w); });
    }
    else if (auto* chk = qobject_cast<QCheckBox*>(w)) {
        connect(chk, &QCheckBox::toggled, this, [this, w](bool) { onWidgetChanged(w); });
    }
    else if (auto* le = qobject_cast<QLineEdit*>(w)) {
        connect(le, &QLineEdit::editingFinished, this, [this, w]() { onWidgetChanged(w); });
    }
    else if (auto* btn = qobject_cast<QPushButton*>(w)) {
        if (btn->isCheckable())
            connect(btn, &QPushButton::toggled, this, [this, w](bool) { onWidgetChanged(w); });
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
    else if (prefix == "MS" || prefix == "M")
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
    QString cmd = line;
    if (cmd.contains("init "))
    {
        if (cmd.contains("DM160"))
        {
            HWND hwndDM160 = reinterpret_cast<HWND>(ui->dock_DM160->winId());
            deviceManager->load("DM160", "COM0", hwndDM160);
        }
        else if (cmd.contains("MS7504"))
        {
            HWND hwndMS7504 = reinterpret_cast<HWND>(ui->dock_MS7504->winId());
            deviceManager->load("MS7504", "COM0", hwndMS7504);
        }
    }
    else if (cmd.contains("initccd"))
    {
        qDebug() << "Start Camera Init";
        deviceManager->initCCD();
    }
    else if (cmd.contains("freedevice"))
    {
        deviceManager->freeAllDevices();
    }
    else if (cmd.contains("infodm160"))
    {
        deviceManager->setCurrWL("dm160", 1);
    }
    else if (cmd.contains("infoms7504"))
    {
        deviceManager->setCurrWL("ms7504", 1);
    }
    else if (cmd.contains("show"))
    {
        deviceManager->showWindow();
    }
    else if (cmd.contains("ccdframe"))
    {
        deviceManager->readFrame();
        // frame will arrive via frameReady signal
    }
    else
    {
        qDebug() << "Unknown command";
    }
}

void MainWindow::loadAll()
{
    qDebug() << "Start Detector Init.";
    deviceManager->initCCD();

    HWND hwnd = reinterpret_cast<HWND>(this->winId());
    deviceManager->load("DM160", "COM5", hwnd);
    deviceManager->load("MS7504", "COM6", hwnd);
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

void MainWindow::on_PU_P1_StartButton_clicked()
{
    if (!m_measEngine || m_scanRunning)
        return;

    if (deviceManager->status("MS7504") != DeviceStatus::Ready
        || deviceManager->status("HS101") != DeviceStatus::Ready)
        return;

    const paramconv::TimeValue exposure =
        paramconv::normalizeTime(ui->PU_P1_ExposValue->value(), ui->PU_P1_ExposUnit->currentIndex());
    if (!exposure.ok) {
        appendLog(QStringLiteral("ERROR: exposure does not fit into 0..65535 in the selected unit"));
        return;
    }
    if (exposure.rounded)
        appendLog(QStringLiteral("WARNING: exposure rounded to %1 (unit %2)").arg(exposure.value).arg(exposure.unit));

    deviceState->setValue(QStringLiteral("HS101"), QStringLiteral("Exposure"), exposure.value);
    deviceState->setValue(QStringLiteral("HS101"), QStringLiteral("ExpUnit"), exposure.unit);
    deviceState->setValue(QStringLiteral("MS7504"), QStringLiteral("WL"), ui->PU_P1_WavelengthStart->value());

    const int acquireTimeoutMs = static_cast<int>(paramconv::timeToMs(exposure.value, exposure.unit))
                                 + ccdTimeouts.acquireMarginMs;

    QMetaObject::invokeMethod(m_measEngine, "runSingleFrame", Qt::QueuedConnection,
                              Q_ARG(int, acquireTimeoutMs));
}

void MainWindow::on_PU_P2_StartButton_clicked()
{
    if (!m_measEngine || m_scanRunning)
        return;

    if (deviceManager->status("MS7504") != DeviceStatus::Ready
        || deviceManager->status("HS101") != DeviceStatus::Ready)
        return;

    const paramconv::TimeValue exposure =
        paramconv::normalizeTime(ui->PU_P2_ExposValue->value(), ui->PU_P2_ExposUnit->currentIndex());
    if (!exposure.ok) {
        appendLog(QStringLiteral("ERROR: exposure does not fit into 0..65535 in the selected unit"));
        return;
    }
    if (exposure.rounded)
        appendLog(QStringLiteral("WARNING: exposure rounded to %1 (unit %2)").arg(exposure.value).arg(exposure.unit));

    deviceState->setValue(QStringLiteral("HS101"), QStringLiteral("Exposure"), exposure.value);
    deviceState->setValue(QStringLiteral("HS101"), QStringLiteral("ExpUnit"), exposure.unit);

    ScanParams params;
    params.mono = QStringLiteral("MS7504");
    params.startWL = ui->PU_P2_WavelengthStart->value();
    params.stopWL = ui->PU_P2_WavelengthStop->value();
    params.acquireTimeoutMs = static_cast<int>(paramconv::timeToMs(exposure.value, exposure.unit))
                              + ccdTimeouts.acquireMarginMs;

    m_panoramaX.clear();
    m_panoramaY.clear();
    spectrumView->removeLayer("Panorama");

    QMetaObject::invokeMethod(m_measEngine, "runWavelengthScan", Qt::QueuedConnection,
                              Q_ARG(ScanParams, params));
}

void MainWindow::on_PU_P2_StopButton_clicked()
{
    if (m_measEngine)
        m_measEngine->requestAbort();
}

void MainWindow::onScanStarted()
{
    m_scanRunning = true;
    updateScanControls();
}

void MainWindow::onScanStopped()
{
    m_scanRunning = m_measEngine && m_measEngine->isRunning();
    updateScanControls();
}

void MainWindow::onSpectrumFrameReady(const QVector<double>& wavelength, const QVector<double>& intensity)
{
    m_panoramaX += wavelength;
    m_panoramaY += intensity;
    spectrumView->setLayer("Panorama", m_panoramaX, m_panoramaY);
}

void MainWindow::onSingleFrameReady(const QVector<quint16>& frame)
{
    QVector<double> x(frame.size()), y(frame.size());
    for (int i = 0; i < frame.size(); ++i) {
        x[i] = i + 1;
        y[i] = frame[i];
    }
    if (!spectrumView->setCurrentLayerData(x, y)) {
        appendLog(QStringLiteral("WARNING: no layer selected in viewer, frame goes to layer \"Frame\""));
        spectrumView->setLayer(QStringLiteral("Frame"), x, y);
    }
}

void MainWindow::onDeviceStatusChanged(const QString& device, DeviceStatus status)
{
    QString lampName;
    if (device == "DM160")
        lampName = QStringLiteral("DM_STATUS");
    else if (device == "MS7504")
        lampName = QStringLiteral("MS_STATUS");
    else if (device == "HS101")
        lampName = QStringLiteral("CCD1_STATUS");

    if (lampName.isEmpty())
        return;
    if (auto* lamp = findChild<QLabel*>(lampName)) {
        lamp->setStyleSheet(guiutils::lampStyle(status));
        lamp->setToolTip(guiutils::lampTooltip(status));
    }
    updateScanControls();
}

void MainWindow::onTelemetry(const QString& device, const QVariantMap& values)
{
    if (device == "HS101") {
        if (auto* temp = findChild<QLabel*>(QStringLiteral("CCD1_CFG_CURRTEMP")))
            temp->setText(QString::number(values.value("CURRTEMP").toDouble(), 'f', 1));

        const bool overheat = values.value("Overheat").toBool();
        if (overheat && !m_overheatWarned)
            appendLog(QStringLiteral("WARNING: camera overheat"));
        m_overheatWarned = overheat;
    } else if (device == "MS7504") {
        const double wl = values.value("WL").toDouble();
        const double expected = deviceState->deviceParamCurr("MS7504").value("WL").toDouble();
        const bool mismatch = qAbs(wl - expected) > 0.01;
        if (mismatch && !m_wlWarned)
            appendLog(QStringLiteral("WARNING: MS7504 wavelength %1 differs from settings %2")
                          .arg(wl, 0, 'f', 2).arg(expected, 0, 'f', 2));
        m_wlWarned = mismatch;
    }
}

void MainWindow::updateScanControls()
{
    if (!ui || !deviceManager)
        return;

    const bool devicesReady = deviceManager->status("MS7504") == DeviceStatus::Ready
                              && deviceManager->status("HS101") == DeviceStatus::Ready;
    ui->PU_P1_StartButton->setEnabled(devicesReady && !m_scanRunning);
    ui->PU_P2_StartButton->setEnabled(devicesReady && !m_scanRunning);
    ui->PU_P2_StopButton->setEnabled(m_scanRunning);
}

void MainWindow::appendLog(const QString &str)
{
    m_logWindow->appendStr(str);
}

void MainWindow::onDeviceHung(const QString &device, const QString &message)
{
    appendLog(QStringLiteral("ERROR: %1").arg(message));
    QMessageBox::warning(this, QStringLiteral("Прибор не отвечает (%1)").arg(device), message);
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
    event->accept();
}
