#pragma once

#include <QObject>
#include <QMainWindow>

#include "shape.h"

class Editor;
class QAction;
class QEvent;
class QMenu;
class QToolBar;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildMenu();
    void buildToolbar();
    QAction* makeShapeAction(ShapeType type);

    void selectType(ShapeType type);
    void onPoint();
    void onLine();
    void onRect();
    void onEllipse();
    void onAbout();
    void onExit();
    void onInitMenuPopup();
    void onObjectsChanged(int count, int limit);
    void updateWindowTitle();
    bool onNotify(QObject* watched, QEvent* event);

    Editor* editor = nullptr;
    QMenu* objectsMenu = nullptr;
    QToolBar* shapeToolBar = nullptr;
    QAction* pointAction = nullptr;
    QAction* lineAction = nullptr;
    QAction* rectAction = nullptr;
    QAction* ellipseAction = nullptr;
};
