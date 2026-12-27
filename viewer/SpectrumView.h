#pragma once

#include "qcustomplot.h"
#include <QWidget>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMap>
#include <QColor>

namespace Ui { class SpectrumView; }

struct SpectrumLayer {
    QString name;
    QVector<double> x_nm;
    QVector<double> y;
    QColor color;
    bool visible = true;
    QCPGraph* graph = nullptr;
};

class SpectrumView : public QWidget
{
    Q_OBJECT
public:
    explicit SpectrumView(QWidget* parent = nullptr);
    ~SpectrumView() override;

    void setLayer(const QString& name,
                  const QVector<double>& x_nm,
                  const QVector<double>& y,
                  const QColor& color = QColor(0, 114, 178));
    void removeLayer(const QString& name);
    void clearLayers();
    void setLayerVisible(const QString& name, bool visible);
    void autoScale();

    // Для режима pixel (если нужно)
    void setDispersion(double nmPerPixel, double centerWL, double centerPixel = 512.0);

private slots:
    void onAxisModeChanged(int);
    void onMouseMove(QMouseEvent* event);
    void onLayerItemChanged(QListWidgetItem* item);
    void onRemoveLayer();
    void onClearLayers();
    void onAutoScale();
    void onXRangeEdited();
    void onYRangeEdited();

private:
    void initUi();
    void rebuildGraphs();
    QVector<double> convertX(const QVector<double>& x_nm) const;
    double toDisplayX(double nm) const;

    Ui::SpectrumView* ui = nullptr;

    QMap<QString, SpectrumLayer> layers;
    QString currentMode = "nm";

    // Для пересчёта в пиксели
    double dispersion = 0.1;      // нм/пиксель
    double centerWL = 500.0;
    double centerPixel = 512.0;
};
