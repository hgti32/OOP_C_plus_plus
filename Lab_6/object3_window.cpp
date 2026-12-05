#include "object3_window.h"

#include "graph_widget.h"
#include "ipc.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QScreen>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLabel>
#include <QPointF>
#include <QVBoxLayout>
#include <QWidget>

Object3Window::Object3Window(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Object3 — графік y = f(x)"));
    resize(580, 440);

    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect avail = screen->availableGeometry();
        const int x = avail.left() + 420;
        move(x, avail.top() + 28);
    }

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    statusLabel = new QLabel(QStringLiteral("Стан: очікування PLOT від Lab6"), central);
    statusLabel->setWordWrap(true);
    layout->addWidget(statusLabel);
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
        if (statusLabel) {
            statusLabel->setText(
                QStringLiteral("Стан: помилка сервера (%1)").arg(server->errorString()));
        }
        return;
    }
    connect(server, &QLocalServer::newConnection, this, &Object3Window::onNewConnection);
}

void Object3Window::onNewConnection() {
    QLocalSocket* socket = server->nextPendingConnection();
    if (!socket)
        return;

    socket->setProperty("pending", QByteArray());

    connect(socket, &QLocalSocket::readyRead, this, [this, socket]() {
        if (socket->bytesAvailable() > 0)
            handleSocket(socket);
    });

    if (socket->bytesAvailable() > 0)
        handleSocket(socket);
}

void Object3Window::handleSocket(QLocalSocket* socket) {
    if (!socket)
        return;

    QByteArray pending = socket->property("pending").toByteArray();
    pending += socket->readAll();

    int newline = 0;
    while ((newline = pending.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(pending.left(newline).trimmed());
        pending = pending.mid(newline + 1);
        if (!line.isEmpty())
            processCommand(socket, line);
    }
    socket->setProperty("pending", pending);
}

void Object3Window::processCommand(QLocalSocket* socket, const QString& line) {
    auto ack = [socket]() {
        socket->write("OK\n");
        socket->flush();
    };

    if (line.startsWith(QLatin1String("PING"))) {
        ack();
        return;
    }

    if (line.startsWith(QLatin1String("PLOT"))) {
        if (statusLabel)
            statusLabel->setText(QStringLiteral("Стан: обробка PLOT…"));
        ack();
        writeAckFile(plotAckFilePath());
        plotFromClipboard();
        return;
    }
    if (line.startsWith(QLatin1String("QUIT"))) {
        ack();
        close();
        return;
    }

    ack();
}

void Object3Window::plotFromClipboard() {
    const QString text = QGuiApplication::clipboard()->text();

    const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    if (lines.isEmpty()) {
        if (statusLabel)
            statusLabel->setText(QStringLiteral("Стан: немає даних (файл і буфер порожні)"));
        return;
    }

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
    if (statusLabel) {
        statusLabel->setText(pts.isEmpty()
                                 ? QStringLiteral("Стан: не вдалося розібрати точки")
                                 : QStringLiteral("Стан: графік y=f(x) побудовано (%1 точок)").arg(pts.size()));
    }
    show();
    raise();
    activateWindow();
}