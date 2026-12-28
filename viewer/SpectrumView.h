#pragma once

#include "qcustomplot.h"
#include <QWidget>
#include <QComboBox>
#include <QLabel>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMap>
#include <QStringList>
#include <QColor>

namespace Ui { class SpectrumView; }

struct SpectrumLayer {
    QString id;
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

    void setLayer(const QString& id,
                  const QVector<double>& x_nm,
                  const QVector<double>& y,
                  const QColor& color = QColor(0, 114, 178));
    void removeLayer(const QString& id);
    void clearLayers();
    void setLayerVisible(const QString& id, bool visible);
    bool setCurrentLayerData(const QVector<double>& x_nm, const QVector<double>& y);
    QString currentLayerId() const;
    void autoScale();

    // Для режима pixel (если нужно)
    void setDispersion(double nmPerPixel, double centerWL, double centerPixel = 512.0);

private slots:
    void onAxisModeChanged(int);
    void onMouseMove(QMouseEvent* event);
    void onTableItemChanged(QTableWidgetItem* item);
    void onAddLayer();
    void onRemoveLayer();
    void onClearLayers();
    void onSaveLayer();
    void onMoveLayerUp();
    void onMoveLayerDown();
    void onAutoScale();
    void onXRangeEdited();
    void onYRangeEdited();
    void updateButtons();

private:
    void initUi();
    bool eventFilter(QObject* watched, QEvent* event) override;
    void rebuildAll();
    void rebuildTable();
    void rebuildGraphs();
    void moveLayer(const QString& id, int delta);
    void selectLayer(const QString& id);
    void syncTableVisibility(const QString& id, bool visible);
    QString layerIdAtRow(int row) const;
    bool isNameTaken(const QString& name, const QString& exceptId) const;
    QVector<double> convertX(const QVector<double>& x_nm) const;
    double toDisplayX(double nm) const;

    Ui::SpectrumView* ui = nullptr;

    QMap<QString, SpectrumLayer> layers;
    QStringList m_order;     // порядок слоёв: первый = сверху (поверх графиков)
    bool m_updating = false; // программные изменения таблицы, сигналы игнорируются
    QString m_pressedLayerId; // слой, который тянут мышью
    QString currentMode = "nm";

    // Для пересчёта в пиксели
    double dispersion = 0.1;      // нм/пиксель
    double centerWL = 500.0;
    double centerPixel = 512.0;
};
