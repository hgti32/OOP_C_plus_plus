#include "object3_window.h"

#include "graph_widget.h"
#include "ipc.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLabel>
#include <QPointF>
#include <QVBoxLayout>
#include <QWidget>

Object3Window::Object3Window(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Object3 — графік y = f(x)"));
    resize(560, 420);
    move(500, 80);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->addWidget(new QLabel(QStringLiteral("Очікування команди PLOT від Lab6 (читання буфера обміну)…")));
    graph = new GraphWidget(central);
    layout->addWidget(graph);
    setCentralWidget(central);

    startServer();
}

void Object3Window::startServer() {
    server = new QLocalServer(this);
    server->setSocketOptions(QLocalServer::WorldAccessOption);
    QLocalServer::removeServer(QLatin1String(kObject3ServerName()));
    if (!server->listen(QLatin1String(kObject3ServerName()))) {
        qWarning("Object3: listen failed: %s", qPrintable(server->errorString()));
        return;
    }
    connect(server, &QLocalServer::newConnection, this, &Object3Window::onNewConnection);
}

void Object3Window::onNewConnection() {
    QLocalSocket* socket = server->nextPendingConnection();
    if (!socket)
        return;

    connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
        if (socket->bytesAvailable() > 0)
            handleSocket(socket);
    });

    if (socket->bytesAvailable() > 0)
        handleSocket(socket);
}

void Object3Window::handleSocket(QLocalSocket* socket) {
    if (!socket || socket->property("lab6_done").toBool())
        return;

    const QByteArray raw = socket->readAll();
    if (raw.isEmpty())
        return;

    socket->setProperty("lab6_done", true);

    const QString msg = QString::fromUtf8(raw).trimmed();

    auto ack = [socket]() {
        socket->write("OK\n");
        socket->flush();
    };

    if (msg.startsWith(QLatin1String("PLOT"))) {
        ack();
        writeAckFile(plotAckFilePath());
        plotFromClipboard();
        return;
    }
    if (msg.startsWith(QLatin1String("QUIT"))) {
        ack();
        close();
        return;
    }

    ack();
}

void Object3Window::plotFromClipboard() {
    const QString text = QGuiApplication::clipboard()->text();
    const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (lines.isEmpty())
        return;

    int start = 0;
    if (lines[0].startsWith(clipboardDataMimeHint()))
        start = 1;

    QVector<QPointF> pts;
    for (int i = start; i < lines.size(); ++i) {
        const QStringList pair = lines[i].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (pair.size() != 2)
            continue;
        pts.append(QPointF(pair[0].toDouble(), pair[1].toDouble()));
    }

    graph->setPoints(pts);
    raise();
    activateWindow();
}