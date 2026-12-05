#include "object2_window.h"

#include "ipc.h"

#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QScreen>
#include <QHeaderView>
#include <QLabel>
#include <QLocalServer>
#include <QLocalSocket>
#include <QRandomGenerator>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QEventLoop>
#include <QWidget>

Object2Window::Object2Window(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Object2 — пари (x, y)"));
    resize(400, 460);

    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect avail = screen->availableGeometry();
        move(avail.left() + 12, avail.top() + 28);
    }

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    statusLabel = new QLabel(QStringLiteral("Стан: очікування GEN від Lab6"), central);
    statusLabel->setWordWrap(true);
    layout->addWidget(statusLabel);
    layout->addWidget(new QLabel(QStringLiteral("Згенеровані точки (x, y):")));

    table = new QTableWidget(central);
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels({QStringLiteral("x"), QStringLiteral("y")});
    table->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(table);
    setCentralWidget(central);

    startServer();
}

void Object2Window::startServer() {
    server = new QLocalServer(this);
    server->setSocketOptions(QLocalServer::WorldAccessOption);
    QLocalServer::removeServer(QLatin1String(kObject2ServerName()));
    if (!server->listen(QLatin1String(kObject2ServerName()))) {
        if (statusLabel) {
            statusLabel->setText(
                QStringLiteral("Не вдалося відкрити локальний сервер (%1).\n"
                               "Закрий інші копії Object2 і перезапусти.")
                    .arg(server->errorString()));
        }
        return;
    }
    connect(server, &QLocalServer::newConnection, this, &Object2Window::onNewConnection);
}

void Object2Window::onNewConnection() {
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

void Object2Window::handleSocket(QLocalSocket* socket) {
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

void Object2Window::processCommand(QLocalSocket* socket, const QString& line) {
    auto reply = [socket](const QByteArray& code) {
        socket->write(code);
        socket->flush();
    };

    if (line.startsWith(QLatin1String("PING"))) {
        reply("OK\n");
        return;
    }

    const QStringList parts = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);

    if (parts.size() >= 6 && parts[0] == QLatin1String("GEN")) {
        const int n = parts[1].toInt();
        if (statusLabel)
            statusLabel->setText(QStringLiteral("Стан: обробка GEN (nPoint=%1)…").arg(n));
        generatePoints(n, parts[2].toInt(), parts[3].toInt(), parts[4].toInt(), parts[5].toInt());
        writeAckFile(genAckFilePath());
        reply("OK\n");
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        return;
    }
    if (!parts.isEmpty() && parts[0] == QLatin1String("QUIT")) {
        reply("OK\n");
        close();
        return;
    }

    reply("ERR\n");
}

void Object2Window::generatePoints(int n, int xMin, int xMax, int yMin, int yMax) {
    if (n < 1)
        n = 1;
    if (xMin > xMax)
        qSwap(xMin, xMax);
    if (yMin > yMax)
        qSwap(yMin, yMax);

    points.clear();
    points.reserve(n);
    table->clearContents();
    table->setRowCount(n);

    auto* rng = QRandomGenerator::global();
    for (int i = 0; i < n; ++i) {
        const int x = rng->bounded(xMin, xMax + 1);
        const int y = rng->bounded(yMin, yMax + 1);
        points.append({x, y});
        table->setItem(i, 0, new QTableWidgetItem(QString::number(x)));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(y)));
    }

    publishToClipboard();
    table->resizeColumnsToContents();
    if (statusLabel)
        statusLabel->setText(QStringLiteral("Дані згенеровано (%1 точок).").arg(n));
    show();
    raise();
    activateWindow();
}

void Object2Window::publishToClipboard() const {
    QString text = clipboardDataMimeHint() + QLatin1Char('\n');
    for (const PointPair& p : points)
        text += QString::number(p.x) + QLatin1Char(' ') + QString::number(p.y) + QLatin1Char('\n');

    QGuiApplication::clipboard()->setText(text);
}