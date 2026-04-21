#pragma once

#include <QWidget>

class TelemetryController;

class TelemetryMapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TelemetryMapWidget(TelemetryController *controller, QWidget *parent = nullptr);

    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPointF mapPoint(double latitude, double longitude, const QRectF &rect) const;

    TelemetryController *m_controller = nullptr;
};
