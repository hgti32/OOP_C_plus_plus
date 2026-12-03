#include "shape.h"

#include <QPainter>
#include <cmath>
#include <vector>

using namespace std;

namespace {

struct Point2 {
    int x = 0;
    int y = 0;
};

vector<Point2> isometricCubeVertices(int x1, int y1, int x2, int y2) {
    const QRect base = rectFromCorners(x1, y1, x2, y2);
    const int depth = max(8, min(base.width(), base.height()) / 3);

    const Point2 front[4] = {
        {base.left(), base.bottom()},
        {base.right(), base.bottom()},
        {base.right(), base.top()},
        {base.left(), base.top()},
    };

    vector<Point2> verts;
    verts.reserve(8);
    for (const Point2& p : front)
        verts.push_back(p);
    for (const Point2& p : front)
        verts.push_back({p.x + depth, p.y - depth});
    return verts;
}

}  // namespace

QString shapeTypeKey(ShapeType type) {
    switch (type) {
    case ShapeType::Point:
        return QStringLiteral("Point");
    case ShapeType::Line:
        return QStringLiteral("Line");
    case ShapeType::Rect:
        return QStringLiteral("Rect");
    case ShapeType::Ellipse:
        return QStringLiteral("Ellipse");
    case ShapeType::LineWithCircles:
        return QStringLiteral("LineWithCircles");
    case ShapeType::CubeWireframe:
        return QStringLiteral("CubeWireframe");
    }
    return {};
}

bool shapeTypeFromKey(const QString& key, ShapeType& out) {
    if (key == QLatin1String("Point")) {
        out = ShapeType::Point;
        return true;
    }
    if (key == QLatin1String("Line")) {
        out = ShapeType::Line;
        return true;
    }
    if (key == QLatin1String("Rect")) {
        out = ShapeType::Rect;
        return true;
    }
    if (key == QLatin1String("Ellipse")) {
        out = ShapeType::Ellipse;
        return true;
    }
    if (key == QLatin1String("LineWithCircles")) {
        out = ShapeType::LineWithCircles;
        return true;
    }
    if (key == QLatin1String("CubeWireframe")) {
        out = ShapeType::CubeWireframe;
        return true;
    }
  return false;
}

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
    case ShapeType::LineWithCircles:
        return QStringLiteral("Лінія з кружечками");
    case ShapeType::CubeWireframe:
        return QStringLiteral("Каркас куба");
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

void drawIsometricCubeWire(QPainter& painter, int x1, int y1, int x2, int y2) {
    const vector<Point2> v = isometricCubeVertices(x1, y1, x2, y2);

    const int edges[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    };

    for (const auto& edge : edges)
        painter.drawLine(v[edge[0]].x, v[edge[0]].y, v[edge[1]].x, v[edge[1]].y);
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

void RectShape::showFrontFaceContour(QPainter& painter) const {
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rectFromCorners(xs1, ys1, xs2, ys2));
}

void EllipseShape::Show(QPainter& painter) {
    painter.setPen(QPen(Qt::black, 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(rectFromCorners(xs1, ys1, xs2, ys2));
}

void LineWithCirclesShape::Show(QPainter& painter) {
    const int x1 = xs1;
    const int y1 = ys1;
    const int x2 = xs2;
    const int y2 = ys2;

    LineShape::Show(painter);

    constexpr int r = 6;
    EllipseShape startCircle;
    EllipseShape endCircle;
    startCircle.Set(x1 - r, y1 - r, x1 + r, y1 + r);
    endCircle.Set(x2 - r, y2 - r, x2 + r, y2 + r);
    startCircle.Show(painter);
    endCircle.Show(painter);
}

void CubeWireframeShape::Show(QPainter& painter) {
    const int x1 = xs1;
    const int y1 = ys1;
    const int x2 = xs2;
    const int y2 = ys2;

    const vector<Point2> v = isometricCubeVertices(x1, y1, x2, y2);

    // Лицьова грань — виклик RectShape::Show (контур без заливки).
    RectShape frontFace;
    frontFace.Set(x1, y1, x2, y2);
    painter.setPen(QPen(QColor(0, 60, 120), 2));
    frontFace.showFrontFaceContour(painter);

    // Ребра, крім лицьової грані (вона вже від прямокутника).
    const int edges[8][2] = {
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    };

    LineShape edge;
    for (const auto& e : edges) {
        edge.Set(v[e[0]].x, v[e[0]].y, v[e[1]].x, v[e[1]].y);
        edge.Show(painter);
    }
}