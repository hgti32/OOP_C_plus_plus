#include "mainwindow.h"

#include "myeditor.h"
#include "mytable.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QFileDialog>
#include <QHelpEvent>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QStatusBar>
#include <QToolBar>
#include <QToolTip>

namespace {

QIcon makeShapeIcon(ShapeType type) {
    constexpr int side = 32;
    qreal dpr = 1.0;
    if (QGuiApplication::primaryScreen())
        dpr = QGuiApplication::primaryScreen()->devicePixelRatio();

    QPixmap pixmap(qRound(side * dpr), qRound(side * dpr));
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(QPen(Qt::black, 2));

    switch (type) {
    case ShapeType::Point:
        painter.setBrush(Qt::black);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(QPointF(16, 16), 3.5, 3.5);
        break;
    case ShapeType::Line:
        painter.drawLine(QPointF(7, 25), QPointF(25, 7));
        break;
    case ShapeType::Rect:
        painter.setBrush(Qt::white);
        painter.drawRect(QRectF(7, 8, 18, 16));
        break;
    case ShapeType::Ellipse:
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(QRectF(6, 8, 20, 16));
        break;
    case ShapeType::LineWithCircles:
        painter.setBrush(Qt::NoBrush);
        painter.drawLine(QPointF(6, 26), QPointF(26, 6));
        painter.setBrush(QColor(120, 200, 255));
        painter.setPen(QPen(QColor(0, 80, 160), 2));
        painter.drawEllipse(QPointF(6, 26), 3.5, 3.5);
        painter.drawEllipse(QPointF(26, 6), 3.5, 3.5);
        break;
    case ShapeType::CubeWireframe:
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(8, 12, 14, 12));
        painter.drawLine(QPointF(22, 12), QPointF(26, 8));
        painter.drawLine(QPointF(22, 24), QPointF(26, 20));
        painter.drawLine(QPointF(26, 8), QPointF(26, 20));
        painter.drawLine(QPointF(8, 12), QPointF(12, 8));
        painter.drawLine(QPointF(8, 24), QPointF(12, 20));
        painter.drawLine(QPointF(12, 8), QPointF(12, 20));
        break;
    }

    return QIcon(pixmap);
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    resize(960, 640);

    myEditor = MyEditor::instance(this);
    setCentralWidget(myEditor);

    myTable = new MyTable();
    myTable->setAttribute(Qt::WA_QuitOnClose, false);
    myTable->setWindowFlag(Qt::Window);

    connect(myEditor, &MyEditor::objectsChanged, this, &MainWindow::onObjectsChanged);
    connect(myEditor, &MyEditor::objectsChanged, this, &MainWindow::refreshTable);
    connect(myTable, &MyTable::rowSelected, this, &MainWindow::onTableRowSelected);
    connect(myTable, &MyTable::rowDeleteRequested, this, &MainWindow::onTableRowDelete);

    menuBar()->setNativeMenuBar(false);
    buildMenu();
    buildToolbar();

    qApp->installEventFilter(this);
    onObjectsChanged(0, MyEditor::N);
    selectType(ShapeType::Rect);
    refreshTable();
}

MainWindow::~MainWindow() {
    if (myTable) {
        myTable->close();
        delete myTable;
        myTable = nullptr;
    }
    MyEditor::destroyInstance();
    myEditor = nullptr;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (myTable)
        myTable->close();
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (event->type() == QEvent::ToolTip) {
        auto* widget = qobject_cast<QWidget*>(watched);
        if (widget && shapeToolBar && shapeToolBar->isAncestorOf(widget))
            return onNotify(watched, event);
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::buildMenu() {
    QMenu* fileMenu = menuBar()->addMenu(QStringLiteral("Файл"));
    fileMenu->addAction(QStringLiteral("Зберегти об'єкти..."), this, &MainWindow::onSaveFile);
    fileMenu->addAction(QStringLiteral("Завантажити об'єкти..."), this, &MainWindow::onLoadFile);
    fileMenu->addSeparator();
    QAction* exitAction = fileMenu->addAction(QStringLiteral("Вихід"));
    connect(exitAction, &QAction::triggered, this, &MainWindow::onExit);

    tableAction = menuBar()->addAction(QStringLiteral("Таблиця"));
    tableAction->setCheckable(true);
    connect(tableAction, &QAction::toggled, this, &MainWindow::onToggleTable);

    objectsMenu = menuBar()->addMenu(QStringLiteral("Об'єкти"));
    connect(objectsMenu, &QMenu::aboutToShow, this, &MainWindow::onInitMenuPopup);

    QMenu* helpMenu = menuBar()->addMenu(QStringLiteral("Довідка"));
    QAction* aboutAction = helpMenu->addAction(QStringLiteral("Про програму..."));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::buildToolbar() {
    shapeToolBar = addToolBar(QStringLiteral("Об'єкти"));
    shapeToolBar->setMovable(false);
    shapeToolBar->setIconSize(QSize(28, 28));
    shapeToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    pointAction = makeShapeAction(ShapeType::Point);
    lineAction = makeShapeAction(ShapeType::Line);
    rectAction = makeShapeAction(ShapeType::Rect);
    ellipseAction = makeShapeAction(ShapeType::Ellipse);
    lineCirclesAction = makeShapeAction(ShapeType::LineWithCircles);
    cubeAction = makeShapeAction(ShapeType::CubeWireframe);

    auto* group = new QActionGroup(this);
    group->setExclusive(true);

    QAction* actions[] = {
        pointAction, lineAction, rectAction, ellipseAction, lineCirclesAction, cubeAction,
    };
    for (QAction* action : actions) {
        group->addAction(action);
        objectsMenu->addAction(action);
        shapeToolBar->addAction(action);
        connect(action, &QAction::triggered, this, &MainWindow::onShapeActionTriggered);
    }
}

QAction* MainWindow::makeShapeAction(ShapeType type) {
    const QString name = shapeTypeName(type);
    auto* action = new QAction(makeShapeIcon(type), name, this);
    action->setToolTip(name);
    action->setCheckable(true);
    action->setData(static_cast<int>(type));
    return action;
}

void MainWindow::selectType(ShapeType type) {
    if (!myEditor)
        return;
    myEditor->setType(type);
    onInitMenuPopup();
    updateWindowTitle();
}

void MainWindow::onShapeActionTriggered() {
    const auto* action = qobject_cast<QAction*>(sender());
    if (!action)
        return;
    selectType(static_cast<ShapeType>(action->data().toInt()));
}

void MainWindow::updateWindowTitle() {
    if (!myEditor)
        return;
    setWindowTitle(QStringLiteral("Lab5 - [Поточний об'єкт: %1]").arg(shapeTypeName(myEditor->type())));
}

void MainWindow::onAbout() {
    QMessageBox::about(
        this,
        QStringLiteral("Про програму"),
        QStringLiteral(
            "Лабораторна робота №5\n"
            "Журнал 24 — класичний Singleton MyEditor\n"
            "Таблиця MyTable, CSV, виділення/видалення рядка"));
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onToggleTable(bool visible) {
    if (!myTable)
        return;
    if (visible) {
        refreshTable();
        myTable->show();
        myTable->raise();
    } else {
        myTable->hide();
    }
}

void MainWindow::onSaveFile() {
    const QString path =
        QFileDialog::getSaveFileName(this, QStringLiteral("Зберегти CSV"), QString(), QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    if (!myEditor->saveToCsv(path))
        QMessageBox::warning(this, QStringLiteral("Помилка"), QStringLiteral("Не вдалося зберегти файл."));
}

void MainWindow::onLoadFile() {
    const QString path =
        QFileDialog::getOpenFileName(this, QStringLiteral("Завантажити CSV"), QString(), QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty())
        return;
    if (!myEditor->loadFromCsv(path)) {
        QMessageBox::warning(this, QStringLiteral("Помилка"), QStringLiteral("Не вдалося завантажити файл."));
        return;
    }
    refreshTable();
}

void MainWindow::refreshTable() {
    if (!myEditor || !myTable)
        return;

    const auto records = myEditor->records();
    QVector<MyTable::Row> rows;
    rows.reserve(records.size());
    for (const ShapeRecord& rec : records) {
        rows.append({shapeTypeName(rec.type), rec.x1, rec.y1, rec.x2, rec.y2});
    }
    myTable->setRows(rows);
}

void MainWindow::onTableRowSelected(int index) {
    if (myEditor)
        myEditor->setHighlightIndex(index);
}

void MainWindow::onTableRowDelete(int index) {
    if (!myEditor)
        return;
    if (myEditor->removeAt(index))
        refreshTable();
}

void MainWindow::onInitMenuPopup() {
    if (!myEditor)
        return;

    pointAction->setChecked(myEditor->type() == ShapeType::Point);
    lineAction->setChecked(myEditor->type() == ShapeType::Line);
    rectAction->setChecked(myEditor->type() == ShapeType::Rect);
    ellipseAction->setChecked(myEditor->type() == ShapeType::Ellipse);
    lineCirclesAction->setChecked(myEditor->type() == ShapeType::LineWithCircles);
    cubeAction->setChecked(myEditor->type() == ShapeType::CubeWireframe);
}

void MainWindow::onObjectsChanged(int count, int limit) {
    if (count >= limit) {
        statusBar()->showMessage(QStringLiteral("Досягнуто межу масиву: %1 об'єктів").arg(limit));
        return;
    }
    statusBar()->showMessage(QStringLiteral("Об'єктів: %1 / %2").arg(count).arg(limit));
}

bool MainWindow::onNotify(QObject* watched, QEvent* event) {
    auto* helpEvent = static_cast<QHelpEvent*>(event);
    auto* widget = qobject_cast<QWidget*>(watched);
    if (!widget)
        return false;

    const QString text = widget->toolTip();
    if (text.isEmpty())
        return false;

    QToolTip::showText(helpEvent->globalPos(), text, widget);
    return true;
}