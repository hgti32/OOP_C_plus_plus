#include "mainwindow.h"

#include "myeditor.h"

#include <QAction>
#include <QActionGroup>
#include <QApplication>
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

}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    resize(960, 640);

    myEditor = new MyEditor();
    setCentralWidget(myEditor);
    connect(myEditor, &MyEditor::objectsChanged, this, &MainWindow::onObjectsChanged);

    menuBar()->setNativeMenuBar(false);
    buildMenu();
    buildToolbar();

    qApp->installEventFilter(this);
    onObjectsChanged(0, MyEditor::N);
    selectType(ShapeType::Rect);
}

MainWindow::~MainWindow() {
    delete takeCentralWidget();
    myEditor = nullptr;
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
    QAction* exitAction = fileMenu->addAction(QStringLiteral("Вихід"));
    connect(exitAction, &QAction::triggered, this, &MainWindow::onExit);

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
    setWindowTitle(QStringLiteral("Lab4 - [Поточний об'єкт: %1]").arg(shapeTypeName(myEditor->type())));
}

void MainWindow::onAbout() {
    QMessageBox::about(
        this,
        QStringLiteral("Про програму"),
        QStringLiteral(
            "Лабораторна робота №4\n"
            "Графічний редактор об'єктів\n\n"
            "Номер у журналі: 24 (парний)\n"
            "Динамічний об'єкт MyEditor\n"
            "Гумовий слід — пунктирний\n"
            "Додаткові фігури: лінія з кружечками,\n"
            "каркас куба (множинне успадкування)"));
}

void MainWindow::onExit() {
    close();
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