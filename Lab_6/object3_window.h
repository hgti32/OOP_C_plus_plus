#pragma once

#include <QMainWindow>

class GraphWidget;
class QLocalServer;
class QLocalSocket;

class Object3Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Object3Window(QWidget* parent = nullptr);

    void plotFromClipboard();

private:
    void startServer();
    void onNewConnection();
    void handleSocket(QLocalSocket* socket);

    QLocalServer* server = nullptr;
    GraphWidget* graph = nullptr;
};