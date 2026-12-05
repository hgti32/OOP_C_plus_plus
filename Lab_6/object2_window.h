#pragma once

#include <QMainWindow>
#include <QVector>

class QLabel;
class QLocalServer;
class QLocalSocket;
class QTableWidget;

struct PointPair {
    int x = 0;
    int y = 0;
};

class Object2Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Object2Window(QWidget* parent = nullptr);

private:
    void startServer();
    void onNewConnection();
    void handleSocket(QLocalSocket* socket);
    void processCommand(QLocalSocket* socket, const QString& line);
    void generatePoints(int n, int xMin, int xMax, int yMin, int yMax);
    void publishToClipboard() const;

    QLocalServer* server = nullptr;
    QTableWidget* table = nullptr;
    QLabel* statusLabel = nullptr;
    QVector<PointPair> points;
};