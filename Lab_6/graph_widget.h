#pragma once

#include <QWidget>
#include <QVector>

class QPointF;

class GraphWidget : public QWidget {
    Q_OBJECT

public:
    explicit GraphWidget(QWidget* parent = nullptr);

    void setPoints(const QVector<QPointF>& points);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<QPointF> points_;
};