#pragma once

#include <QObject>
#include <QMainWindow>

#include "shape.h"

class MyEditor;
class QAction;
class QEvent;
class QMenu;
class QToolBar;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildMenu();
    void buildToolbar();
    QAction* makeShapeAction(ShapeType type);

    void selectType(ShapeType type);
    void onShapeActionTriggered();
    void onAbout();
    void onExit();
    void onInitMenuPopup();
    void onObjectsChanged(int count, int limit);
    void updateWindowTitle();
    bool onNotify(QObject* watched, QEvent* event);

    MyEditor* myEditor = nullptr;

    QMenu* objectsMenu = nullptr;
    QToolBar* shapeToolBar = nullptr;

    QAction* pointAction = nullptr;
    QAction* lineAction = nullptr;
    QAction* rectAction = nullptr;
    QAction* ellipseAction = nullptr;
    QAction* lineCirclesAction = nullptr;
    QAction* cubeAction = nullptr;
};