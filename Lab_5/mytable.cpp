#include "mytable.h"

#include <QHeaderView>
#include <QKeyEvent>
#include <QTableWidget>
#include <QVBoxLayout>

MyTable::MyTable(QWidget* parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("Таблиця графічних об'єктів"));
    resize(480, 360);

    table = new QTableWidget(this);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels(
        {QStringLiteral("Назва"), QStringLiteral("x1"), QStringLiteral("y1"), QStringLiteral("x2"),
         QStringLiteral("y2")});
    table->horizontalHeader()->setStretchLastSection(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    connect(table, &QTableWidget::currentCellChanged, this, &MyTable::onCurrentCellChanged);
    table->installEventFilter(this);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(table);
    setLayout(layout);
}

void MyTable::setRows(const QVector<Row>& rows) {
    table->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(rows[i].name));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(rows[i].x1)));
        table->setItem(i, 2, new QTableWidgetItem(QString::number(rows[i].y1)));
        table->setItem(i, 3, new QTableWidgetItem(QString::number(rows[i].x2)));
        table->setItem(i, 4, new QTableWidgetItem(QString::number(rows[i].y2)));
    }
}

void MyTable::onCurrentCellChanged(int row, int /*column*/, int /*prevRow*/, int /*prevColumn*/) {
    if (row < 0)
        return;
    lastRow_ = row;
    emit rowSelected(row);
}

void MyTable::onDeleteKey() {
    if (lastRow_ >= 0)
        emit rowDeleteRequested(lastRow_);
}

bool MyTable::eventFilter(QObject* watched, QEvent* event) {
    if (watched == table && event->type() == QEvent::KeyPress) {
        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_Delete || keyEvent->key() == Qt::Key_Backspace) {
            onDeleteKey();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}