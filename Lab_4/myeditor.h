#pragma once

#include <QObject>
#include <QWidget>

#include "shape.h"

class QMouseEvent;
class QPaintEvent;
class QPainter;

class MyEditor : public QWidget {
    Q_OBJECT

public:
    static constexpr int N = 225;

    explicit MyEditor(QWidget* parent = nullptr);
    ~MyEditor() override;

    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void setType(ShapeType type);
    ShapeType type() const { return currentType; }

signals:
    void objectsChanged(int count, int limit);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    Shape* createShape(ShapeType type, int x1, int y1, int x2, int y2) const;
    bool addShape(Shape* shape);
    void drawRubber(QPainter& painter) const;

    Shape* pcshape[N] = {};
    int shapeCount = 0;
    ShapeType currentType = ShapeType::Rect;
    bool drawing = false;
    int startX = 0;
    int startY = 0;
    int prevX = 0;
    int prevY = 0;
};