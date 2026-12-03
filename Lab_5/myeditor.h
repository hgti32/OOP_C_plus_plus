#pragma once

#include <QObject>
#include <QVector>
#include <QWidget>

#include "shape.h"

class QFile;
class QMouseEvent;
class QPaintEvent;

struct ShapeRecord {
    ShapeType type = ShapeType::Point;
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
};

// Класичний Singleton (журнал 24 — парний).
class MyEditor : public QWidget {
    Q_OBJECT

public:
    static constexpr int N = 225;

    static MyEditor* instance(QWidget* parent = nullptr);
    static void destroyInstance();

    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void setType(ShapeType type);
    ShapeType type() const { return currentType; }

    int shapeCount() const { return shapeCount_; }
    QVector<ShapeRecord> records() const;
    ShapeType shapeTypeAt(int index) const;

    void setHighlightIndex(int index);
    int highlightIndex() const { return highlightIndex_; }

    bool removeAt(int index);
    void clearShapes();

    bool saveToCsv(const QString& path) const;
    bool loadFromCsv(const QString& path);

signals:
    void objectsChanged(int count, int limit);
    void highlightChanged(int index);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    explicit MyEditor(QWidget* parent = nullptr);
    ~MyEditor() override;

    Shape* createShape(ShapeType type, int x1, int y1, int x2, int y2) const;
    bool addShape(Shape* shape, ShapeType type);
    void drawRubber(QPainter& painter) const;
    void drawHighlight(QPainter& painter, int index) const;

    static MyEditor* s_instance;

    Shape* pcshape[N] = {};
    ShapeType storedType[N] = {};
    int shapeCount_ = 0;
    int highlightIndex_ = -1;
    ShapeType currentType = ShapeType::Rect;
    bool drawing = false;
    int startX = 0;
    int startY = 0;
    int prevX = 0;
    int prevY = 0;
};