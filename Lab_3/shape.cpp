#include "shape.h"

#include <QPainter>
#include <cstdlib>

using namespace std;

QString shapeTypeName(ShapeType type) {
    switch (type) {
    case ShapeType::Point:
        return QStringLiteral("Крапка");
    case ShapeType::Line:
        return QStringLiteral("Лінія");
    case ShapeType::Rect:
        return QStringLiteral("Прямокутник");
    case ShapeType::Ellipse:
        return QStringLiteral("Еліпс");
    }
    return {};
}

QRect rectFromCorners(int x1, int y1, int x2, int y2) {
    return QRect(QPoint(x1, y1), QPoint(x2, y2)).normalized();
}

QRect rectFromCenter(int cx, int cy, int x, int y) {
    const int dx = abs(x - cx);
    const int dy = abs(y - cy);
    return QRect(QPoint(cx - dx, cy - dy), QPoint(cx + dx, cy + dy));
}

void PointShape::Show(QPainter& painter) {
    painter.setPen(QPen(Qt::black, 3, Qt::SolidLine, Qt::RoundCap));
    painter.drawPoint(xs1, ys1);
}

void LineShape::Show(QPainter& painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.drawLine(xs1, ys1, xs2, ys2);
}

void RectShape::Show(QPainter& painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(Qt::white);
    painter.drawRect(rectFromCenter(xs1, ys1, xs2, ys2));
}

void EllipseShape::Show(QPainter& painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(rectFromCorners(xs1, ys1, xs2, ys2));
}
