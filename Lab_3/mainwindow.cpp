#include "mainwindow.h"

#include "editor.h"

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
    }

    return QIcon(pixmap);
}

}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Lab3");
    resize(960, 640);

    editor = new Editor(this);
    setCentralWidget(editor);
    connect(editor, &Editor::objectsChanged, this, &MainWindow::onObjectsChanged);

    menuBar()->setNativeMenuBar(false);
    buildMenu();
    buildToolbar();

    qApp->installEventFilter(this);
    onObjectsChanged(0, Editor::N);
    selectType(ShapeType::Rect);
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
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    QAction* exitAction = fileMenu->addAction("Вихід");
    connect(exitAction, &QAction::triggered, this, &MainWindow::onExit);

    objectsMenu = menuBar()->addMenu("Об'єкти");
    connect(objectsMenu, &QMenu::aboutToShow, this, &MainWindow::onInitMenuPopup);

    QMenu* helpMenu = menuBar()->addMenu("Довідка");
    QAction* aboutAction = helpMenu->addAction("Про програму...");
    connect(aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
}

void MainWindow::buildToolbar() {
    shapeToolBar = addToolBar("Об'єкти");
    shapeToolBar->setMovable(false);
    shapeToolBar->setIconSize(QSize(28, 28));
    shapeToolBar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    pointAction = makeShapeAction(ShapeType::Point);
    lineAction = makeShapeAction(ShapeType::Line);
    rectAction = makeShapeAction(ShapeType::Rect);
    ellipseAction = makeShapeAction(ShapeType::Ellipse);

    auto* group = new QActionGroup(this);
    group->setExclusive(true);

    QAction* actions[] = {pointAction, lineAction, rectAction, ellipseAction};
    for (QAction* action : actions) {
        group->addAction(action);
        objectsMenu->addAction(action);
        shapeToolBar->addAction(action);
    }

    connect(pointAction, &QAction::triggered, this, &MainWindow::onPoint);
    connect(lineAction, &QAction::triggered, this, &MainWindow::onLine);
    connect(rectAction, &QAction::triggered, this, &MainWindow::onRect);
    connect(ellipseAction, &QAction::triggered, this, &MainWindow::onEllipse);
}

QAction* MainWindow::makeShapeAction(ShapeType type) {
    const QString name = shapeTypeName(type);
    auto* action = new QAction(makeShapeIcon(type), name, this);
    action->setToolTip(name);
    action->setCheckable(true);
    return action;
}

void MainWindow::selectType(ShapeType type) {
    editor->setType(type);
    onInitMenuPopup();
    updateWindowTitle();
}

void MainWindow::updateWindowTitle() {
  setWindowTitle(QStringLiteral("Lab3 - [Поточний об'єкт: %1]").arg(shapeTypeName(editor->type())));
}

void MainWindow::onPoint() { selectType(ShapeType::Point); }
void MainWindow::onLine() { selectType(ShapeType::Line); }
void MainWindow::onRect() { selectType(ShapeType::Rect); }
void MainWindow::onEllipse() { selectType(ShapeType::Ellipse); }

void MainWindow::onAbout() {
    QMessageBox::about(
        this,
        "Про програму",
        "Лабораторна робота №3\n"
        "Графічний редактор об'єктів\n\n"
        "Номер у журналі: 24\n"
        "Лаб.3: Ж = Жлаб2 + 1 = 25\n"
        "Статичний масив 225, слід червоний,\n"
        "тип об'єкта — у заголовку вікна");
}

void MainWindow::onExit() {
    close();
}

void MainWindow::onInitMenuPopup() {
    pointAction->setChecked(editor->type() == ShapeType::Point);
    lineAction->setChecked(editor->type() == ShapeType::Line);
    rectAction->setChecked(editor->type() == ShapeType::Rect);
    ellipseAction->setChecked(editor->type() == ShapeType::Ellipse);
}

void MainWindow::onObjectsChanged(int count, int limit) {
    if (count >= limit) {
        statusBar()->showMessage(QString("Досягнуто межу масиву: %1 об'єктів").arg(limit));
        return;
    }
    statusBar()->showMessage(QString("Об'єктів: %1 / %2").arg(count).arg(limit));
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
