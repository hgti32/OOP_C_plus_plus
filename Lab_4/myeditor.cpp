#include "myeditor.h"

#include <QMouseEvent>
#include <QPainter>

MyEditor::MyEditor(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::CrossCursor);
    setMinimumSize(400, 300);
    setAutoFillBackground(true);

    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
}

MyEditor::~MyEditor() {
    for (int i = 0; i < shapeCount; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
}

void MyEditor::setType(ShapeType type) {
    currentType = type;
    if (!drawing)
        return;

    drawing = false;
    releaseMouse();
    update();
}

void MyEditor::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton)
        return;

    const QPoint point = event->position().toPoint();

    if (currentType == ShapeType::Point) {
        addShape(createShape(ShapeType::Point, point.x(), point.y(), point.x(), point.y()));
        update();
        return;
    }

    drawing = true;
    startX = prevX = point.x();
    startY = prevY = point.y();
    grabMouse();
    update();
}

void MyEditor::mouseMoveEvent(QMouseEvent* event) {
    if (!drawing)
        return;

    const QPoint point = event->position().toPoint();
    prevX = point.x();
    prevY = point.y();
    update();
}

void MyEditor::mouseReleaseEvent(QMouseEvent* event) {
    if (!drawing || event->button() != Qt::LeftButton)
        return;

    const QPoint point = event->position().toPoint();
    prevX = point.x();
    prevY = point.y();
    drawing = false;
    releaseMouse();

    addShape(createShape(currentType, startX, startY, prevX, prevY));
    update();
}

void MyEditor::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    for (int i = 0; i < shapeCount; ++i) {
        if (pcshape[i])
            pcshape[i]->Show(painter);
    }

    if (drawing)
        drawRubber(painter);
}

Shape* MyEditor::createShape(ShapeType type, int x1, int y1, int x2, int y2) const {
    Shape* shape = nullptr;
    switch (type) {
    case ShapeType::Point:
        shape = new PointShape();
        break;
    case ShapeType::Line:
        shape = new LineShape();
        break;
    case ShapeType::Rect:
        shape = new RectShape();
        break;
    case ShapeType::Ellipse:
        shape = new EllipseShape();
        break;
    case ShapeType::LineWithCircles:
        shape = new LineWithCirclesShape();
        break;
    case ShapeType::CubeWireframe:
        shape = new CubeWireframeShape();
        break;
    }
    if (shape)
        shape->Set(x1, y1, x2, y2);
    return shape;
}

bool MyEditor::addShape(Shape* shape) {
    if (!shape)
        return false;

    if (shapeCount >= N) {
        delete shape;
        emit objectsChanged(shapeCount, N);
        return false;
    }

    pcshape[shapeCount++] = shape;
    emit objectsChanged(shapeCount, N);
    return true;
}

void MyEditor::drawRubber(QPainter& painter) const {
    painter.setPen(QPen(Qt::darkGray, 1, Qt::DotLine));
    painter.setBrush(Qt::NoBrush);

    switch (currentType) {
    case ShapeType::Point:
        break;
    case ShapeType::Line:
        painter.drawLine(startX, startY, prevX, prevY);
        break;
    case ShapeType::LineWithCircles: {
        painter.drawLine(startX, startY, prevX, prevY);
        constexpr int r = 6;
        painter.drawEllipse(QRect(startX - r, startY - r, 2 * r, 2 * r));
        painter.drawEllipse(QRect(prevX - r, prevY - r, 2 * r, 2 * r));
        break;
    }
    case ShapeType::Rect:
        painter.drawRect(rectFromCenter(startX, startY, prevX, prevY));
        break;
    case ShapeType::Ellipse:
        painter.drawEllipse(rectFromCorners(startX, startY, prevX, prevY));
        break;
    case ShapeType::CubeWireframe:
        drawIsometricCubeWire(painter, startX, startY, prevX, prevY);
        break;
    }
}