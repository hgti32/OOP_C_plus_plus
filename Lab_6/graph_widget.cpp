#include "graph_widget.h"

#include <QPaintEvent>
#include <QPainter>
#include <QtMath>
#include <algorithm>

void GraphWidget::setPoints(const QVector<QPointF>& points) {
    points_ = points;
    std::sort(points_.begin(), points_.end(), [](const QPointF& a, const QPointF& b) { return a.x() < b.x(); });
    update();
}

GraphWidget::GraphWidget(QWidget* parent) : QWidget(parent) {
    setMinimumSize(480, 360);
}

void GraphWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    const int margin = 48;
    const QRect plot = rect().adjusted(margin, margin, -margin, -margin);

    painter.setPen(Qt::black);
    painter.drawRect(plot);
    painter.drawLine(plot.bottomLeft(), plot.topLeft());
    painter.drawLine(plot.bottomLeft(), plot.bottomRight());

    painter.drawText(plot.bottomRight() + QPoint(6, 16), QStringLiteral("x"));
    painter.drawText(plot.topLeft() + QPoint(-24, -6), QStringLiteral("y"));

    if (points_.isEmpty()) {
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Немає даних"));
        return;
    }

    qreal minX = points_.first().x();
    qreal maxX = points_.last().x();
    qreal minY = points_.first().y();
    qreal maxY = points_.first().y();
    for (const QPointF& p : points_) {
        minY = qMin(minY, p.y());
        maxY = qMax(maxY, p.y());
    }
    if (qFuzzyCompare(minX, maxX))
        maxX = minX + 1.0;
    if (qFuzzyCompare(minY, maxY)) {
        minY -= 1.0;
        maxY += 1.0;
    }

    const auto mapX = [&](qreal x) {
        return plot.left() + (x - minX) / (maxX - minX) * plot.width();
    };
    const auto mapY = [&](qreal y) {
        return plot.bottom() - (y - minY) / (maxY - minY) * plot.height();
    };

    painter.setPen(QPen(Qt::blue, 2));
    for (int i = 1; i < points_.size(); ++i)
        painter.drawLine(QPointF(mapX(points_[i - 1].x()), mapY(points_[i - 1].y())),
                         QPointF(mapX(points_[i].x()), mapY(points_[i].y())));

    painter.setPen(Qt::darkGray);
    painter.drawText(plot.bottomLeft() + QPoint(0, 24), QString::number(minX, 'f', 0));
    painter.drawText(plot.bottomRight() + QPoint(-24, 24), QString::number(maxX, 'f', 0));
    painter.drawText(plot.topLeft() + QPoint(-36, 0), QString::number(maxY, 'f', 0));
    painter.drawText(plot.bottomLeft() + QPoint(-36, 0), QString::number(minY, 'f', 0));
}