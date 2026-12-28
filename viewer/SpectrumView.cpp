#include "SpectrumView.h"
#include "ui_SpectrumView.h"
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <QMouseEvent>
#include <QTextStream>
#include <QApplication>
#include <QHeaderView>

SpectrumView::SpectrumView(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::SpectrumView)
{
    ui->setupUi(this);
    initUi();
}

SpectrumView::~SpectrumView()
{
    delete ui;
}

void SpectrumView::initUi()
{
    ui->VWR_mainLayout->setStretch(1, 1);

    connect(ui->VWR_axisModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SpectrumView::onAxisModeChanged);

    ui->VWR_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    ui->VWR_plot->axisRect()->setupFullAxesBox();
    ui->VWR_plot->xAxis->setLabel("Wavelength (nm)");
    ui->VWR_plot->yAxis->setLabel("Intensity");
    ui->VWR_plot->legend->setVisible(true);
    ui->VWR_plot->setAntialiasedElements(QCP::aePlottables);
    connect(ui->VWR_plot, &QCustomPlot::mouseMove, this, &SpectrumView::onMouseMove);

    QTableWidget* table = ui->VWR_layersList;
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->viewport()->installEventFilter(this);
    connect(table, &QTableWidget::itemChanged, this, &SpectrumView::onTableItemChanged);
    connect(table, &QTableWidget::itemSelectionChanged, this, &SpectrumView::updateButtons);

    connect(ui->VWR_btnAdd, &QPushButton::clicked, this, &SpectrumView::onAddLayer);
    connect(ui->VWR_btnRemove, &QPushButton::clicked, this, &SpectrumView::onRemoveLayer);
    connect(ui->VWR_btnClear,  &QPushButton::clicked, this, &SpectrumView::onClearLayers);
    connect(ui->VWR_btnSave, &QPushButton::clicked, this, &SpectrumView::onSaveLayer);
    connect(ui->VWR_btnUp, &QPushButton::clicked, this, &SpectrumView::onMoveLayerUp);
    connect(ui->VWR_btnDown, &QPushButton::clicked, this, &SpectrumView::onMoveLayerDown);

    connect(ui->VWR_xMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(ui->VWR_xMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(ui->VWR_yMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);
    connect(ui->VWR_yMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);

    connect(ui->VWR_btnAuto, &QPushButton::clicked, this, &SpectrumView::onAutoScale);

    updateButtons();
}

bool SpectrumView::eventFilter(QObject* watched, QEvent* event)
{
    QTableWidget* table = ui->VWR_layersList;
    if (watched != table->viewport())
        return QWidget::eventFilter(watched, event);

    switch (event->type()) {
    case QEvent::MouseButtonPress: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        const int row = table->rowAt(mouse->pos().y());
        const QWidget* focus = QApplication::focusWidget();
        const bool editing = focus && focus != table && table->isAncestorOf(focus);
        if (mouse->button() == Qt::LeftButton && row >= 0 && !editing)
            m_pressedLayerId = layerIdAtRow(row);
        break;
    }
    case QEvent::MouseMove: {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (m_pressedLayerId.isEmpty() || !(mouse->buttons() & Qt::LeftButton))
            break;
        const int target = table->rowAt(mouse->pos().y());
        if (target < 0)
            break;
        // Строки таблицы совпадают с m_order: переносим слой по одной позиции до строки под курсором
        for (int idx = m_order.indexOf(m_pressedLayerId); idx >= 0 && idx != target;
             idx = m_order.indexOf(m_pressedLayerId)) {
            moveLayer(m_pressedLayerId, idx < target ? 1 : -1);
        }
        break;
    }
    case QEvent::MouseButtonRelease:
        m_pressedLayerId.clear();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void SpectrumView::setLayer(const QString& id,
                            const QVector<double>& x_nm,
                            const QVector<double>& y,
                            const QColor& color)
{
    auto it = layers.find(id);
    if (it == layers.end()) {
        SpectrumLayer layer;
        layer.id = id;
        layer.name = id;
        layer.x_nm = x_nm;
        layer.y = y;
        layer.color = color;
        layers.insert(id, layer);
        m_order.prepend(id);
        rebuildAll();
        return;
    }

    it->x_nm = x_nm;
    it->y = y;
    it->color = color;
    if (it->graph) {
        it->graph->setPen(QPen(color, 1.5));
        it->graph->setData(convertX(it->x_nm), it->y);
        ui->VWR_plot->replot();
    } else {
        rebuildGraphs();
    }
}

bool SpectrumView::setCurrentLayerData(const QVector<double>& x_nm, const QVector<double>& y)
{
    const QString id = currentLayerId();
    if (!layers.contains(id))
        return false;
    setLayer(id, x_nm, y, layers[id].color);
    return true;
}

void SpectrumView::removeLayer(const QString& id)
{
    if (!layers.contains(id))
        return;
    layers.remove(id);
    m_order.removeAll(id);
    rebuildAll();
}

void SpectrumView::clearLayers()
{
    layers.clear();
    m_order.clear();
    rebuildAll();
}

void SpectrumView::setLayerVisible(const QString& id, bool visible)
{
    auto it = layers.find(id);
    if (it == layers.end())
        return;
    it->visible = visible;
    if (it->graph)
        it->graph->setVisible(visible);
    syncTableVisibility(id, visible);
    ui->VWR_plot->replot();
}

void SpectrumView::rebuildAll()
{
    rebuildTable();
    rebuildGraphs();
}

void SpectrumView::rebuildTable()
{
    const QString selected = currentLayerId();
    QTableWidget* table = ui->VWR_layersList;

    m_updating = true;
    table->setRowCount(0);
    for (const QString& id : m_order) {
        const SpectrumLayer& L = layers[id];
        const int row = table->rowCount();
        table->insertRow(row);

        auto* nameItem = new QTableWidgetItem(L.name);
        nameItem->setData(Qt::UserRole, L.id);
        nameItem->setForeground(L.color);
        nameItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsEnabled);
        table->setItem(row, 0, nameItem);

        auto* visItem = new QTableWidgetItem;
        visItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        visItem->setCheckState(L.visible ? Qt::Checked : Qt::Unchecked);
        table->setItem(row, 1, visItem);
    }
    m_updating = false;

    selectLayer(selected);
    updateButtons();
}

void SpectrumView::rebuildGraphs()
{
    ui->VWR_plot->clearGraphs();

    // Графики добавляются от нижнего к верхнему: поздно добавленный рисуется поверх
    for (int i = m_order.size() - 1; i >= 0; --i) {
        SpectrumLayer& L = layers[m_order[i]];
        QCPGraph* g = ui->VWR_plot->addGraph();
        g->setName(L.name);
        g->setPen(QPen(L.color, 1.5));
        g->setData(convertX(L.x_nm), L.y);
        g->setVisible(L.visible);
        L.graph = g;
    }
    ui->VWR_plot->replot();
}

void SpectrumView::moveLayer(const QString& id, int delta)
{
    const int idx = m_order.indexOf(id);
    const int target = idx + delta;
    if (idx < 0 || target < 0 || target >= m_order.size())
        return;
    m_order.swapItemsAt(idx, target);
    rebuildAll();
}

void SpectrumView::selectLayer(const QString& id)
{
    QTableWidget* table = ui->VWR_layersList;
    for (int row = 0; row < table->rowCount(); ++row) {
        if (layerIdAtRow(row) == id) {
            table->setCurrentCell(row, 0);
            return;
        }
    }
    table->clearSelection();
}

void SpectrumView::syncTableVisibility(const QString& id, bool visible)
{
    QTableWidget* table = ui->VWR_layersList;
    for (int row = 0; row < table->rowCount(); ++row) {
        if (layerIdAtRow(row) != id)
            continue;
        QTableWidgetItem* visItem = table->item(row, 1);
        const Qt::CheckState state = visible ? Qt::Checked : Qt::Unchecked;
        if (visItem && visItem->checkState() != state) {
            m_updating = true;
            visItem->setCheckState(state);
            m_updating = false;
        }
        return;
    }
}

QString SpectrumView::currentLayerId() const
{
    const int row = ui->VWR_layersList->currentRow();
    return row < 0 ? QString() : layerIdAtRow(row);
}

QString SpectrumView::layerIdAtRow(int row) const
{
    QTableWidgetItem* nameItem = ui->VWR_layersList->item(row, 0);
    return nameItem ? nameItem->data(Qt::UserRole).toString() : QString();
}

bool SpectrumView::isNameTaken(const QString& name, const QString& exceptId) const
{
    for (auto it = layers.constBegin(); it != layers.constEnd(); ++it) {
        if (it.key() != exceptId && it->name == name)
            return true;
    }
    return false;
}

QVector<double> SpectrumView::convertX(const QVector<double>& x_nm) const
{
    QVector<double> out;
    out.reserve(x_nm.size());
    for (double nm : x_nm)
        out.append(toDisplayX(nm));
    return out;
}

double SpectrumView::toDisplayX(double nm) const
{
    if (currentMode == "pixel")
        return (nm - centerWL) / dispersion + centerPixel;
    if (currentMode == "cm⁻¹" || currentMode == "cm-1")
        return (nm > 0) ? 1e7 / nm : 0;
    return nm;
}

void SpectrumView::onAxisModeChanged(int)
{
    currentMode = ui->VWR_axisModeCombo->currentText();
    ui->VWR_plot->xAxis->setLabel(currentMode == "nm" ? "Wavelength (nm)" :
                                  currentMode == "pixel" ? "Pixel" : "Wavenumber (cm⁻¹)");
    rebuildGraphs();
}

void SpectrumView::onMouseMove(QMouseEvent* event)
{
    double x = ui->VWR_plot->xAxis->pixelToCoord(event->pos().x());
    double y = ui->VWR_plot->yAxis->pixelToCoord(event->pos().y());
    ui->VWR_cursorLabel->setText(QString("X: %1    Y: %2")
                                 .arg(x, 0, 'f', 2)
                                 .arg(y, 0, 'f', 0));
}

void SpectrumView::onTableItemChanged(QTableWidgetItem* item)
{
    if (m_updating || !item)
        return;

    if (item->column() == 1) {
        setLayerVisible(layerIdAtRow(item->row()), item->checkState() == Qt::Checked);
        return;
    }

    const QString id = layerIdAtRow(item->row());
    auto it = layers.find(id);
    if (it == layers.end())
        return;

    const QString name = item->text().trimmed();
    if (name.isEmpty() || isNameTaken(name, id)) {
        m_updating = true;
        item->setText(it->name);
        m_updating = false;
        return;
    }

    it->name = name;
    if (it->graph)
        it->graph->setName(name);
    if (item->text() != name) {
        m_updating = true;
        item->setText(name);
        m_updating = false;
    }
    ui->VWR_plot->replot();
}

void SpectrumView::onAddLayer()
{
    int n = 1;
    QString id;
    do {
        id = QString("Слой %1").arg(n++);
    } while (layers.contains(id) || isNameTaken(id, QString()));

    const QColor color = QColor::fromHsv((m_order.size() * 67) % 360, 200, 200);
    setLayer(id, QVector<double>(), QVector<double>(), color);
    selectLayer(id);
}

void SpectrumView::onRemoveLayer()
{
    const QString id = currentLayerId();
    const int idx = m_order.indexOf(id);
    if (idx < 0)
        return;

    // Выделение переходит на слой под удалённым, для последнего — на слой над ним
    QString next;
    if (idx + 1 < m_order.size())
        next = m_order[idx + 1];
    else if (idx > 0)
        next = m_order[idx - 1];

    removeLayer(id);
    selectLayer(next);
    ui->VWR_layersList->setFocus();
}

void SpectrumView::onClearLayers() { clearLayers(); }

void SpectrumView::onSaveLayer()
{
    const QString id = currentLayerId();
    if (!layers.contains(id))
        return;

    const SpectrumLayer& L = layers[id];
    const QString path = QFileDialog::getSaveFileName(this, "Сохранить слой",
                                                      L.name + ".txt",
                                                      "Текст (*.txt)");
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Сохранение слоя", file.errorString());
        return;
    }

    QTextStream out(&file);
    const int count = qMin(L.x_nm.size(), L.y.size());
    for (int i = 0; i < count; ++i)
        out << QString::number(L.x_nm[i], 'g', 10) << '\t'
            << QString::number(L.y[i], 'g', 10) << '\n';
}

void SpectrumView::onMoveLayerUp() { moveLayer(currentLayerId(), -1); }

void SpectrumView::onMoveLayerDown() { moveLayer(currentLayerId(), 1); }

void SpectrumView::updateButtons()
{
    const QString id = currentLayerId();
    const int idx = m_order.indexOf(id);
    const bool has = idx >= 0;

    ui->VWR_btnRemove->setEnabled(has);
    ui->VWR_btnSave->setEnabled(has);
    ui->VWR_btnUp->setEnabled(idx > 0);
    ui->VWR_btnDown->setEnabled(has && idx < m_order.size() - 1);
}

void SpectrumView::onAutoScale()
{
    ui->VWR_plot->rescaleAxes();
    ui->VWR_plot->replot();
}

void SpectrumView::onXRangeEdited()
{
    bool ok1, ok2;
    double mn = ui->VWR_xMinEdit->text().toDouble(&ok1);
    double mx = ui->VWR_xMaxEdit->text().toDouble(&ok2);
    if (ok1 && ok2 && mx > mn) {
        ui->VWR_plot->xAxis->setRange(mn, mx);
        ui->VWR_plot->replot();
    }
}

void SpectrumView::onYRangeEdited()
{
    bool ok1, ok2;
    double mn = ui->VWR_yMinEdit->text().toDouble(&ok1);
    double mx = ui->VWR_yMaxEdit->text().toDouble(&ok2);
    if (ok1 && ok2 && mx > mn) {
        ui->VWR_plot->yAxis->setRange(mn, mx);
        ui->VWR_plot->replot();
    }
}

void SpectrumView::autoScale() { onAutoScale(); }

void SpectrumView::setDispersion(double nmPerPixel, double cWL, double cPix)
{
    dispersion = nmPerPixel;
    centerWL = cWL;
    centerPixel = cPix;
}
