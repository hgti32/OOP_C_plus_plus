#pragma once

#include <QObject>
#include <QVector>
#include <QWidget>

// Окремий модуль таблиці (без #include myeditor.h).
class QTableWidget;

class MyTable : public QWidget {
    Q_OBJECT

public:
    struct Row {
        QString name;
        int x1 = 0;
        int y1 = 0;
        int x2 = 0;
        int y2 = 0;
    };

    explicit MyTable(QWidget* parent = nullptr);

    void setRows(const QVector<Row>& rows);

signals:
    void rowSelected(int index);
    void rowDeleteRequested(int index);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void onCurrentCellChanged(int row, int column, int prevRow, int prevColumn);
    void onDeleteKey();

    QTableWidget* table = nullptr;
    int lastRow_ = -1;
};