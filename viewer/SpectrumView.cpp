#include "SpectrumView.h"
#include "ui_SpectrumView.h"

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

    connect(ui->VWR_layersList, &QListWidget::itemChanged, this, &SpectrumView::onLayerItemChanged);
    connect(ui->VWR_btnRemove, &QPushButton::clicked, this, &SpectrumView::onRemoveLayer);
    connect(ui->VWR_btnClear,  &QPushButton::clicked, this, &SpectrumView::onClearLayers);

    connect(ui->VWR_xMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(ui->VWR_xMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onXRangeEdited);
    connect(ui->VWR_yMinEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);
    connect(ui->VWR_yMaxEdit, &QLineEdit::editingFinished, this, &SpectrumView::onYRangeEdited);

    connect(ui->VWR_btnAuto, &QPushButton::clicked, this, &SpectrumView::onAutoScale);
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
        ui->VWR_plot->replot();
    }
}

void SpectrumView::rebuildGraphs()
{
    ui->VWR_plot->clearGraphs();
    ui->VWR_layersList->clear();

    for (auto it = layers.begin(); it != layers.end(); ++it) {
        SpectrumLayer& L = it.value();
        QCPGraph* g = ui->VWR_plot->addGraph();
        g->setName(L.name);
        g->setPen(QPen(L.color, 1.5));
        g->setData(convertX(L.x_nm), L.y);
        g->setVisible(L.visible);
        L.graph = g;

        auto* item = new QListWidgetItem(L.name, ui->VWR_layersList);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(L.visible ? Qt::Checked : Qt::Unchecked);
        item->setData(Qt::UserRole, L.name);
        item->setForeground(L.color);
    }
    ui->VWR_plot->replot();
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

void SpectrumView::onLayerItemChanged(QListWidgetItem* item)
{
    QString name = item->data(Qt::UserRole).toString();
    bool vis = item->checkState() == Qt::Checked;
    setLayerVisible(name, vis);
}

void SpectrumView::onRemoveLayer()
{
    auto* item = ui->VWR_layersList->currentItem();
    if (!item) return;
    removeLayer(item->data(Qt::UserRole).toString());
}

void SpectrumView::onClearLayers() { clearLayers(); }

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
