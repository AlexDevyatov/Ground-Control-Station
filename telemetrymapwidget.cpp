#include "telemetrymapwidget.h"

#include "telemetrycontroller.h"

#include <QPainter>
#include <QPainterPath>
#include <QVariantMap>

namespace {
QColor trailColor()
{
    return QColor(QStringLiteral("#57c7ff"));
}
}

TelemetryMapWidget::TelemetryMapWidget(TelemetryController *controller, QWidget *parent)
    : QWidget(parent)
    , m_controller(controller)
{
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    if (m_controller) {
        connect(m_controller, &TelemetryController::trailChanged, this, qOverload<>(&TelemetryMapWidget::update));
    }
}

QSize TelemetryMapWidget::minimumSizeHint() const
{
    return QSize(540, 420);
}

void TelemetryMapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    painter.fillRect(rect(), QColor(QStringLiteral("#07141d")));

    const QRectF contentRect = rect().adjusted(18.0, 18.0, -18.0, -18.0);

    painter.setPen(QPen(QColor(QStringLiteral("#123247")), 1.0));
    for (int row = 1; row < 9; ++row) {
        const qreal y = contentRect.top() + (contentRect.height() * row / 9.0);
        painter.drawLine(QPointF(contentRect.left(), y), QPointF(contentRect.right(), y));
    }

    for (int column = 1; column < 11; ++column) {
        const qreal x = contentRect.left() + (contentRect.width() * column / 11.0);
        painter.drawLine(QPointF(x, contentRect.top()), QPointF(x, contentRect.bottom()));
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QStringLiteral("#0e2637")));
    painter.drawRoundedRect(QRectF(contentRect.left() + 12.0, contentRect.top() + 12.0, 112.0, 34.0), 14.0, 14.0);
    painter.setPen(QColor(QStringLiteral("#8ea8bd")));
    painter.drawText(QRectF(contentRect.left() + 24.0, contentRect.top() + 18.0, 90.0, 20.0),
                     Qt::AlignVCenter | Qt::AlignLeft,
                     QStringLiteral("LIVE TRACK"));

    if (!m_controller) {
        return;
    }

    const QVariantList trail = m_controller->trail();
    if (trail.isEmpty()) {
        return;
    }

    QPainterPath trailPath;
    bool firstPoint = true;

    for (const QVariant &trailItem : trail) {
        const QVariantMap point = trailItem.toMap();
        const QPointF mappedPoint =
            mapPoint(point.value(QStringLiteral("lat")).toDouble(),
                     point.value(QStringLiteral("lon")).toDouble(),
                     contentRect);

        if (firstPoint) {
            trailPath.moveTo(mappedPoint);
            firstPoint = false;
        } else {
            trailPath.lineTo(mappedPoint);
        }
    }

    painter.setPen(QPen(trailColor(), 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawPath(trailPath);

    for (int index = 0; index < trail.size(); ++index) {
        const QVariantMap point = trail.at(index).toMap();
        const QPointF mappedPoint =
            mapPoint(point.value(QStringLiteral("lat")).toDouble(),
                     point.value(QStringLiteral("lon")).toDouble(),
                     contentRect);

        const bool isCurrentPoint = (index == trail.size() - 1);
        const qreal radius = isCurrentPoint ? 9.0 : 4.0;

        painter.setPen(isCurrentPoint ? QPen(QColor(QStringLiteral("#b5ecff")), 1.0) : Qt::NoPen);
        painter.setBrush(isCurrentPoint ? QColor(QStringLiteral("#1fb6ff")) : QColor(QStringLiteral("#2d6680")));
        painter.setOpacity(isCurrentPoint ? 1.0 : 0.55);
        painter.drawEllipse(mappedPoint, radius, radius);
    }

    painter.setOpacity(1.0);
}

QPointF TelemetryMapWidget::mapPoint(double latitude, double longitude, const QRectF &rect) const
{
    const qreal normalizedX = (longitude + 180.0) / 360.0;
    const qreal normalizedY = (90.0 - latitude) / 180.0;

    const qreal clampedX = qBound(0.0, normalizedX, 1.0);
    const qreal clampedY = qBound(0.0, normalizedY, 1.0);

    return QPointF(rect.left() + rect.width() * clampedX, rect.top() + rect.height() * clampedY);
}
