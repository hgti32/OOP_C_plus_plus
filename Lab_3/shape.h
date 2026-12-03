#pragma once

#include <QRect>
#include <QString>

class QPainter;


enum class ShapeType {
    Point,
    Line,
    Rect,
    Ellipse
};

QString shapeTypeName(ShapeType type);

QRect rectFromCorners(int x1, int y1, int x2, int y2);
QRect rectFromCenter(int cx, int cy, int x, int y);

class Shape {
protected:
    int xs1 = 0;
    int ys1 = 0;
    int xs2 = 0;
    int ys2 = 0;

public:
    virtual ~Shape() = default;

    void Set(int x1, int y1, int x2, int y2) {
        xs1 = x1;
        ys1 = y1;
        xs2 = x2;
        ys2 = y2;
    }

    virtual void Show(QPainter& painter) = 0;
};

class PointShape : public Shape {
public:
    void Show(QPainter& painter) override;
};

class LineShape : public Shape {
public:
    void Show(QPainter& painter) override;
};

class RectShape : public Shape {
public:
    void Show(QPainter& painter) override;
};

class EllipseShape : public Shape {
public:
    void Show(QPainter& painter) override;
};
