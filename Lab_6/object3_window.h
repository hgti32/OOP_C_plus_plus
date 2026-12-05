#pragma once

#include <QMainWindow>

class GraphWidget;
class QLabel;
class QLocalServer;
class QLocalSocket;

class Object3Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Object3Window(QWidget* parent = nullptr);

private:
    void startServer();
    void onNewConnection();
    void handleSocket(QLocalSocket* socket);
    void processCommand(QLocalSocket* socket, const QString& line);
    void plotFromClipboard();

    QLocalServer* server = nullptr;
    GraphWidget* graph = nullptr;
    QLabel* statusLabel = nullptr;
};