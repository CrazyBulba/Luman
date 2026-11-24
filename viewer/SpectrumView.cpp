#include "SpectrumView.h"
#include <QGroupBox>
#include <QFormLayout>

SpectrumView::SpectrumView(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void SpectrumView::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);

    // Верхняя панель
    auto* topBar = new QHBoxLayout;
    axisModeCombo = new QComboBox;
    axisModeCombo->addItems({"nm", "pixel", "cm⁻¹"});
    connect(axisModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SpectrumView::onAxisModeChanged);

    cursorLabel = new QLabel("X: —    Y: —");
    cursorLabel->setMinimumWidth(180);
    cursorLabel->setStyleSheet("font-family: Consolas, monospace;");

    topBar->addWidget(new QLabel("Ось X:"));
    topBar->addWidget(axisModeCombo);
    topBar->addStretch();
    topBar->addWidget(cursorLabel);
    mainLayout->addLayout(topBar);

    // График
    plot = new QCustomPlot;
    plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);
    plot->axisRect()->setupFullAxesBox();
    plot->xAxis->setLabel("Wavelength (nm)");
    plot->yAxis->setLabel("Intensity");
    plot->legend->setVisible(true);
    plot->setAntialiasedElements(QCP::aePlottables);
    connect(plot, &QCustomPlot::mouseMove, this, &SpectrumView::onMouseMove);
    mainLayout->addWidget(plot, 1);

    // Нижняя панель: слои + ручной масштаб
    auto* bottom = new QHBoxLayout;

    // Слои
    auto* layersBox = new QGroupBox("Слои");
    auto* layersLay = new QVBoxLayout(layersBox);
    layersList = new QListWidget;
    layersList->setMaximumWidth(180);
    connect(layersList, &QListWidget::itemChanged, this, &SpectrumView::onLayerItemChanged);
    layersLay->addWidget(layersList);

    auto* btnLay = new QHBoxLayout;
    auto* btnRemove = new QPushButton("Удалить");
    auto* btnClear  = new QPushButton("Очистить");
    connect(btnRemove, &QPushButton::clicked, this, &SpectrumView::onRemoveLayer);
    connect(btnClear,  &QPushButton::clicked, this, &SpectrumView::onClearLayers);
    btnLay->addWidget(btnRemove);
    btnLay->addWidget(btnClear);
    layersLay->addLayout(btnLay);
    bottom->addWidget(layersBox);

    // Ручной масштаб
    auto* scaleBox = new QGroupBox("Масштаб");
    auto* scaleForm = new QFormLayout(scaleBox);
    xMinEdit = new QLineEdit; xMaxEdit = new QLineEdit;
    yMinEdit = new QLineEdit; yMaxEdit = new QLineEdit;
    xMinEdit->setPlaceholderText("min");
    xMaxEdit->setPlaceholderText("max");
    yMinEdit->setPlaceholderText("min");
    yMaxEdit->setPlaceholderText("max");

    connect(xMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(xMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(yMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);
    connect(yMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);

    scaleForm->addRow("X min / max", xMinEdit);
    scaleForm->addRow("", xMaxEdit);
    scaleForm->addRow("Y min / max", yMinEdit);
    scaleForm->addRow("", yMaxEdit);

    auto* btnAuto = new QPushButton("Автомасштаб");
    connect(btnAuto, &QPushButton::clicked, this, &SpectrumView::onAutoScale);
    scaleForm->addRow(btnAuto);

    bottom->addWidget(scaleBox);
    bottom->addStretch();
    mainLayout->addLayout(bottom);
}

void SpectrumView::setLayer(const QString& name,
                            const QVector<double>& x_nm,
                            const QVector<double>& y,
                            const QColor& color)
{
    SpectrumLayer layer;
    layer.name = name;
    layer.x_nm = x_nm;
    layer.y = y;
    layer.color = color;
    layer.visible = true;
    layers[name] = layer;
    rebuildGraphs();
}

void SpectrumView::removeLayer(const QString& name)
{
    layers.remove(name);
    rebuildGraphs();
}

void SpectrumView::clearLayers()
{
    layers.clear();
    rebuildGraphs();
}

void SpectrumView::setLayerVisible(const QString& name, bool visible)
{
    if (layers.contains(name)) {
        layers[name].visible = visible;
        if (layers[name].graph)
            layers[name].graph->setVisible(visible);
        plot->replot();
    }
}

void SpectrumView::rebuildGraphs()
{
    plot->clearGraphs();
    layersList->clear();

    for (auto it = layers.begin(); it != layers.end(); ++it) {
        SpectrumLayer& L = it.value();
        QCPGraph* g = plot->addGraph();
        g->setName(L.name);
        g->setPen(QPen(L.color, 1.5));
        g->setData(convertX(L.x_nm), L.y);
        g->setVisible(L.visible);
        L.graph = g;

        auto* item = new QListWidgetItem(L.name, layersList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(L.visible ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, L.name);
        item->setForeground(L.color);
    }
    plot->replot();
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
    currentMode = axisModeCombo->currentText();
    plot->xAxis->setLabel(currentMode == "nm" ? "Wavelength (nm)" :
                          currentMode == "pixel" ? "Pixel" : "Wavenumber (cm⁻¹)");
    rebuildGraphs();
}

void SpectrumView::onMouseMove(QMouseEvent* event)
{
    double x = plot->xAxis->pixelToCoord(event->pos().x());
    double y = plot->yAxis->pixelToCoord(event->pos().y());
    cursorLabel->setText(QString("X: %1    Y: %2")
                         .arg(x, 0, 'f', 2)
                         .arg(y, 0, 'f', 0));
}

void SpectrumView::onLayerItemChanged(QListWidgetItem* item)
{
    QString name = item->data(Qt::UserRole).toString();
    bool vis = item->checkState() == Qt::Checked;
    setLayerVisible(name, vis);
}

void SpectrumView::onRemoveLayer()
{
    auto* item = layersList->currentItem();
    if (!item) return;
    removeLayer(item->data(Qt::UserRole).toString());
}

void SpectrumView::onClearLayers() { clearLayers(); }

void SpectrumView::onAutoScale()
{
    plot->rescaleAxes();
    plot->replot();
}

void SpectrumView::onXRangeEdited()
{
    bool ok1, ok2;
    double mn = xMinEdit->text().toDouble(&ok1);
    double mx = xMaxEdit->text().toDouble(&ok2);
    if (ok1 && ok2 && mx > mn) {
        plot->xAxis->setRange(mn, mx);
        plot->replot();
    }
}

void SpectrumView::onYRangeEdited()
{
    bool ok1, ok2;
    double mn = yMinEdit->text().toDouble(&ok1);
    double mx = yMaxEdit->text().toDouble(&ok2);
    if (ok1 && ok2 && mx > mn) {
        plot->yAxis->setRange(mn, mx);
        plot->replot();
    }
}

void SpectrumView::autoScale() { onAutoScale(); }

void SpectrumView::setDispersion(double nmPerPixel, double cWL, double cPix)
{
    dispersion = nmPerPixel;
    centerWL = cWL;
    centerPixel = cPix;
}