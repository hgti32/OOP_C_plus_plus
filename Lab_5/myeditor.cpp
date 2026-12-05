#include "myeditor.h"

#include <QFile>
#include <QMouseEvent>
#include <QPainter>
#include <QTextStream>

MyEditor* MyEditor::s_instance = nullptr;

MyEditor* MyEditor::instance(QWidget* parent) {
    if (!s_instance)
        s_instance = new MyEditor(parent);
    return s_instance;
}

void MyEditor::destroyInstance() {
    delete s_instance;
    s_instance = nullptr;
}

MyEditor::MyEditor(QWidget* parent) : QWidget(parent) {
    setCursor(Qt::CrossCursor);
    setMinimumSize(400, 300);
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::white);
    setPalette(pal);
}

MyEditor::~MyEditor() {
    clearShapes();
}

void MyEditor::setType(ShapeType type) {
    currentType = type;
    if (!drawing)
        return;
    drawing = false;
    releaseMouse();
    update();
}

void MyEditor::setHighlightIndex(int index) {
    if (index < -1 || index >= shapeCount_)
        index = -1;
    highlightIndex_ = index;
    emit highlightChanged(highlightIndex_);
    update();
}

QVector<ShapeRecord> MyEditor::records() const {
    QVector<ShapeRecord> rows;
    rows.reserve(shapeCount_);
    for (int i = 0; i < shapeCount_; ++i) {
        if (!pcshape[i])
            continue;
        rows.append({storedType[i], pcshape[i]->x1(), pcshape[i]->y1(), pcshape[i]->x2(), pcshape[i]->y2()});
    }
    return rows;
}

ShapeType MyEditor::shapeTypeAt(int index) const {
    if (index < 0 || index >= shapeCount_)
        return ShapeType::Point;
    return storedType[index];
}

bool MyEditor::removeAt(int index) {
    if (index < 0 || index >= shapeCount_)
        return false;

    delete pcshape[index];
    for (int i = index; i < shapeCount_ - 1; ++i) {
        pcshape[i] = pcshape[i + 1];
        storedType[i] = storedType[i + 1];
    }
    pcshape[shapeCount_ - 1] = nullptr;
    --shapeCount_;

    if (highlightIndex_ == index)
        highlightIndex_ = -1;
    else if (highlightIndex_ > index)
        --highlightIndex_;

    emit objectsChanged(shapeCount_, N);
    emit highlightChanged(highlightIndex_);
    update();
    return true;
}

void MyEditor::clearShapes() {
    for (int i = 0; i < shapeCount_; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    shapeCount_ = 0;
    highlightIndex_ = -1;
    emit objectsChanged(shapeCount_, N);
    update();
}

bool MyEditor::saveToCsv(const QString& path) const {
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);
    for (int i = 0; i < shapeCount_; ++i) {
        if (!pcshape[i])
            continue;
        out << shapeTypeKey(storedType[i]) << ',' << pcshape[i]->x1() << ',' << pcshape[i]->y1() << ','
            << pcshape[i]->x2() << ',' << pcshape[i]->y2() << '\n';
    }
    return true;
}

bool MyEditor::loadFromCsv(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    clearShapes();
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        const QStringList parts = line.split(',');
        if (parts.size() != 5)
            continue;

        ShapeType type;
        if (!shapeTypeFromKey(parts[0].trimmed(), type))
            continue;

        const int x1 = parts[1].toInt();
        const int y1 = parts[2].toInt();
        const int x2 = parts[3].toInt();
        const int y2 = parts[4].toInt();

        Shape* shape = createShape(type, x1, y1, x2, y2);
        if (!shape)
            continue;
        if (!addShape(shape, type))
            break;
    }
    return true;
}

void MyEditor::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton)
        return;

    const QPoint point = event->position().toPoint();

    if (currentType == ShapeType::Point) {
        Shape* shape = createShape(ShapeType::Point, point.x(), point.y(), point.x(), point.y());
        addShape(shape, ShapeType::Point);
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

    Shape* shape = createShape(currentType, startX, startY, prevX, prevY);
    addShape(shape, currentType);
    update();
}

void MyEditor::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.fillRect(rect(), Qt::white);

    for (int i = 0; i < shapeCount_; ++i) {
        if (!pcshape[i])
            continue;
        if (i == highlightIndex_)
            drawHighlight(painter, i);
        pcshape[i]->Show(painter);
    }

    if (drawing)
        drawRubber(painter);
}

void MyEditor::drawHighlight(QPainter& painter, int index) const {
    if (index < 0 || index >= shapeCount_ || !pcshape[index])
        return;

    const QRect box =
        QRect(QPoint(pcshape[index]->x1(), pcshape[index]->y1()), QPoint(pcshape[index]->x2(), pcshape[index]->y2()))
            .normalized()
            .adjusted(-4, -4, 4, 4);

    painter.save();
    painter.setPen(QPen(Qt::red, 2, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(box);
    painter.restore();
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

bool MyEditor::addShape(Shape* shape, ShapeType type) {
    if (!shape)
        return false;

    if (shapeCount_ >= N) {
        delete shape;
        emit objectsChanged(shapeCount_, N);
        return false;
    }

    pcshape[shapeCount_] = shape;
    storedType[shapeCount_] = type;
    ++shapeCount_;
    emit objectsChanged(shapeCount_, N);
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