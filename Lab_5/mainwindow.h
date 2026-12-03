#pragma once

#include <QMainWindow>

#include "shape.h"

class MyEditor;
class MyTable;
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
    void closeEvent(QCloseEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void buildMenu();
    void buildToolbar();
    QAction* makeShapeAction(ShapeType type);

    void selectType(ShapeType type);
    void onShapeActionTriggered();
    void onAbout();
    void onExit();
    void onToggleTable(bool visible);
    void onSaveFile();
    void onLoadFile();
    void onInitMenuPopup();
    void onObjectsChanged(int count, int limit);
    void refreshTable();
    void updateWindowTitle();
    bool onNotify(QObject* watched, QEvent* event);

    void onTableRowSelected(int index);
    void onTableRowDelete(int index);

    MyEditor* myEditor = nullptr;
    MyTable* myTable = nullptr;

    QMenu* objectsMenu = nullptr;
    QToolBar* shapeToolBar = nullptr;
    QAction* tableAction = nullptr;

    QAction* pointAction = nullptr;
    QAction* lineAction = nullptr;
    QAction* rectAction = nullptr;
    QAction* ellipseAction = nullptr;
    QAction* lineCirclesAction = nullptr;
    QAction* cubeAction = nullptr;
};