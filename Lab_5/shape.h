#pragma once

#include <QRect>
#include <QString>

class QPainter;

// Лаб.5: журнал 24 — класичний Singleton MyEditor; стилі як у лаб.4.
enum class ShapeType {
    Point,
    Line,
    Rect,
    Ellipse,
    LineWithCircles,
    CubeWireframe
};

QString shapeTypeName(ShapeType type);
QString shapeTypeKey(ShapeType type);
bool shapeTypeFromKey(const QString& key, ShapeType& out);

QRect rectFromCorners(int x1, int y1, int x2, int y2);
QRect rectFromCenter(int cx, int cy, int x, int y);
void drawIsometricCubeWire(QPainter& painter, int x1, int y1, int x2, int y2);

class Shape {
public:
    virtual ~Shape() = default;

    void Set(int x1, int y1, int x2, int y2) {
        xs1 = x1;
        ys1 = y1;
        xs2 = x2;
        ys2 = y2;
    }

    int x1() const { return xs1; }
    int y1() const { return ys1; }
    int x2() const { return xs2; }
    int y2() const { return ys2; }

    virtual void Show(QPainter& painter) = 0;

protected:
    int xs1 = 0;
    int ys1 = 0;
    int xs2 = 0;
    int ys2 = 0;
};

class PointShape : public Shape {
public:
    void Show(QPainter& painter) override;
};

class LineShape : public virtual Shape {
public:
    void Show(QPainter& painter) override;
};

class RectShape : public virtual Shape {
public:
    void Show(QPainter& painter) override;
    // Контур грані куба (два кути), без заливки — виклик із CubeWireframeShape.
    void showFrontFaceContour(QPainter& painter) const;
};

class EllipseShape : public virtual Shape {
public:
    void Show(QPainter& painter) override;
};

class LineWithCirclesShape : public LineShape, public EllipseShape {
public:
    void Show(QPainter& painter) override;
};

class CubeWireframeShape : public LineShape, public RectShape {
public:
    void Show(QPainter& painter) override;
};