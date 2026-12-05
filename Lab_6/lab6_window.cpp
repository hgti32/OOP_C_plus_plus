#include "lab6_window.h"

#include "ipc.h"

#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QGuiApplication>
#include <QLabel>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenuBar>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QSpinBox>
#include <QStatusBar>
#include <QEventLoop>
#include <QThread>
#include <QVBoxLayout>
#include <QWidget>

Lab6Window::Lab6Window(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Lab6 — менеджер"));
    resize(520, 260);
    move(260, 520);

    menuBar()->setNativeMenuBar(false);

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);

    auto* info = new QLabel(
        QStringLiteral(
            "Лабораторна №6, варіант 0 (Ж=24).\n"
            "Меню «Робота» → параметри nPoint, xMin, xMax, yMin, yMax → Виконати."),
        central);
    info->setWordWrap(true);
    layout->addWidget(info);

    auto* runBtn = new QPushButton(QStringLiteral("Виконати варіант 0"), central);
    connect(runBtn, &QPushButton::clicked, this, &Lab6Window::onRunVariant0);
    layout->addWidget(runBtn);

    setCentralWidget(central);

    auto* menu = menuBar()->addMenu(QStringLiteral("Робота"));
    menu->addAction(QStringLiteral("Варіант 0 (точки та графік)"), this, &Lab6Window::onRunVariant0);
    menu->addSeparator();
    menu->addAction(QStringLiteral("Вихід"), this, &QWidget::close);
}

Lab6Window::~Lab6Window() {
    stopManagedProcesses();
}

void Lab6Window::closeEvent(QCloseEvent* event) {
    stopManagedProcesses();
    QMainWindow::closeEvent(event);
}

void Lab6Window::arrangeSessionWindows() {
    // Лише зсуваємо Lab6 вниз по центру, розмір вікна не змінюємо.
    if (QScreen* screen = QGuiApplication::primaryScreen()) {
        const QRect avail = screen->availableGeometry();
        const int x = avail.left() + (avail.width() - width()) / 2;
        const int y = avail.bottom() - height() - 24;
        move(x, qMax(avail.top(), y));
    }
    show();
    raise();
}

QStringList Lab6Window::executablePathCandidates(const QString& target) const {
    QStringList candidates;
    const QDir appDir(QCoreApplication::applicationDirPath());

#if defined(Q_OS_MACOS)
    candidates << appDir.absoluteFilePath(QStringLiteral("../../../%1.app/Contents/MacOS/%1").arg(target));

    QDir siblingBundles(QCoreApplication::applicationDirPath());
    if (siblingBundles.cd(QStringLiteral("../../..")))
        candidates << siblingBundles.absoluteFilePath(QStringLiteral("%1.app/Contents/MacOS/%1").arg(target));
#endif
    candidates << appDir.absoluteFilePath(target);
    return candidates;
}

QString Lab6Window::executablePath(const QString& target) const {
    const QStringList candidates = executablePathCandidates(target);
    for (const QString& path : candidates) {
        if (QFile::exists(path))
            return path;
    }
    return candidates.isEmpty() ? target : candidates.constFirst();
}

bool Lab6Window::pingObject(const QString& serverName, int timeoutMs) const {
    return sendCommand(serverName, QStringLiteral("PING\n"), timeoutMs);
}

bool Lab6Window::waitForObjectReady(const QString& serverName, int timeoutMs) {
    const int step = 80;
    for (int waited = 0; waited < timeoutMs; waited += step) {
        if (pingObject(serverName, step + 200))
            return true;
        QApplication::processEvents(QEventLoop::AllEvents, 40);
        QThread::msleep(static_cast<unsigned long>(step));
    }
    return pingObject(serverName, timeoutMs);
}

bool Lab6Window::waitAckFile(const QString& path, int timeoutMs) const {
    const int step = 50;
    for (int waited = 0; waited < timeoutMs; waited += step) {
        if (QFile::exists(path))
            return true;
        QThread::msleep(static_cast<unsigned long>(step));
    }
    return QFile::exists(path);
}

void Lab6Window::resetSession() {
    stopManagedProcesses();
    QLocalServer::removeServer(QLatin1String(kObject2ServerName()));
    QLocalServer::removeServer(QLatin1String(kObject3ServerName()));
    QFile::remove(genAckFilePath());
    QFile::remove(plotAckFilePath());
    QThread::msleep(200);
    QApplication::processEvents();
}

bool Lab6Window::startManagedObject(QProcess*& proc, const QString& target) {
    const QString server = (target == QLatin1String("Object2")) ? QLatin1String(kObject2ServerName())
                                                                  : QLatin1String(kObject3ServerName());

    if (!proc)
        proc = new QProcess(this);

    const QString path = executablePath(target);
    if (!QFile::exists(path)) {
        const QString tried = executablePathCandidates(target).join(QLatin1Char('\n'));
        QMessageBox::critical(
            this,
            QStringLiteral("Lab6"),
            QStringLiteral(
                "Не знайдено %1 (Lab6 має запустити його сам).\n\n"
                "Перевірені шляхи:\n%2\n\n"
                "Збірка: cmake --build cmake-build-debug --target Lab6 Object2 Object3")
                .arg(target, tried));
        return false;
    }

    if (proc->state() != QProcess::NotRunning) {
        proc->terminate();
        proc->waitForFinished(2000);
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    }

    proc->start(path, {});
    if (!proc->waitForStarted(8000)) {
        QMessageBox::critical(this, QStringLiteral("Lab6"), QStringLiteral("Не вдалося запустити %1").arg(target));
        return false;
    }

    if (!waitForObjectReady(server, 15000)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Lab6"),
            QStringLiteral("%1 не відповідає на PING.\nЗакрий усі копії Object2/Object3 і повтори.")
                .arg(target));
        return false;
    }

    return true;
}

bool Lab6Window::clipboardHasPointRows(const QString& clipText) {
    const QStringList lines = clipText.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    int start = 0;
    if (!lines.isEmpty() && lines[0].startsWith(clipboardDataMimeHint()))
        start = 1;

    for (int i = start; i < lines.size(); ++i) {
        const QStringList pair = lines[i].trimmed().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (pair.size() >= 2)
            return true;
    }
    return false;
}

bool Lab6Window::runRemoteCommand(const QString& serverName, const QString& command, const QString& ackFile,
                                  int timeoutMs) {
    QFile::remove(ackFile);
    if (sendCommand(serverName, command, timeoutMs))
        return true;
    return waitAckFile(ackFile, timeoutMs);
}

bool Lab6Window::sendCommand(const QString& serverName, const QString& command, int timeoutMs) const {
    QLocalSocket socket;
    socket.connectToServer(serverName);
    if (!socket.waitForConnected(timeoutMs))
        return false;

    socket.write(command.toUtf8());
    socket.flush();
    if (!socket.waitForBytesWritten(timeoutMs))
        return false;

    QByteArray reply = socket.readAll();
    if (reply.contains("OK"))
        return true;

    const int step = 50;
    for (int waited = 0; waited < timeoutMs; waited += step) {
        if (socket.bytesAvailable() > 0)
            reply += socket.readAll();
        else
            socket.waitForReadyRead(step);
        reply += socket.readAll();
        if (reply.contains("OK"))
            return true;
        if (socket.state() == QLocalSocket::UnconnectedState)
            break;
    }
    return reply.contains("OK");
}

void Lab6Window::onRunVariant0() {
    QDialog dialog(this);
    dialog.setWindowTitle(QStringLiteral("Параметри варіанту 0"));

    auto* nSpin = new QSpinBox(&dialog);
    nSpin->setRange(1, 500);
    nSpin->setValue(12);
    auto* xMin = new QSpinBox(&dialog);
    auto* xMax = new QSpinBox(&dialog);
    auto* yMin = new QSpinBox(&dialog);
    auto* yMax = new QSpinBox(&dialog);
    for (QSpinBox* box : {xMin, xMax, yMin, yMax, nSpin})
        box->setRange(-10000, 10000);
    xMin->setValue(0);
    xMax->setValue(100);
    yMin->setValue(0);
    yMax->setValue(200);

    auto* form = new QFormLayout(&dialog);
    form->addRow(QStringLiteral("nPoint"), nSpin);
    form->addRow(QStringLiteral("xMin"), xMin);
    form->addRow(QStringLiteral("xMax"), xMax);
    form->addRow(QStringLiteral("yMin"), yMin);
    form->addRow(QStringLiteral("yMax"), yMax);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    if (QPushButton* ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(QStringLiteral("Виконати"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    statusBar()->showMessage(QStringLiteral("Підготовка сеансу (Object2, Object3)…"));
    QApplication::processEvents();

    resetSession();

    if (!startManagedObject(object2Process, QStringLiteral("Object2"))) {
        statusBar()->showMessage(QStringLiteral("Помилка: Object2 не готовий."));
        return;
    }
    statusBar()->showMessage(QStringLiteral("Object2 готовий, запуск Object3…"));
    QApplication::processEvents();

    if (!startManagedObject(object3Process, QStringLiteral("Object3"))) {
        statusBar()->showMessage(QStringLiteral("Помилка: Object3 не готовий."));
        return;
    }

    statusBar()->showMessage(QStringLiteral("Надсилання GEN до Object2…"));
    QApplication::processEvents();

    arrangeSessionWindows();

    const QString genCmd = QStringLiteral("GEN %1 %2 %3 %4 %5\n")
                               .arg(nSpin->value())
                               .arg(xMin->value())
                               .arg(xMax->value())
                               .arg(yMin->value())
                               .arg(yMax->value());

    bool genOk = false;
    for (int attempt = 0; attempt < 3 && !genOk; ++attempt) {
        if (attempt > 0)
            QThread::msleep(300);
        genOk = runRemoteCommand(QLatin1String(kObject2ServerName()), genCmd, genAckFilePath(), 8000);
    }

    const QString clip = QGuiApplication::clipboard()->text();
    if (!genOk || !clipboardHasPointRows(clip)) {
        QMessageBox::warning(this, QStringLiteral("Lab6"),
                             QStringLiteral("Object2 не згенерував точки (GEN / буфер обміну)."));
        statusBar()->showMessage(QStringLiteral("Помилка GEN."));
        return;
    }

    const bool plotOk =
        runRemoteCommand(QLatin1String(kObject3ServerName()), QStringLiteral("PLOT\n"), plotAckFilePath(), 8000);
    if (!plotOk) {
        QMessageBox::warning(this, QStringLiteral("Lab6"),
                             QStringLiteral("Object3 не виконав PLOT (перевір вікно графіка)."));
        return;
    }

    arrangeSessionWindows();
    raise();
    activateWindow();
    statusBar()->showMessage(
        QStringLiteral("Сеанс завершено. Object2 — таблиця, Object3 — графік. Можна повторити «Робота»."));
}

void Lab6Window::stopManagedProcesses() {
    sendCommand(QLatin1String(kObject2ServerName()), QStringLiteral("QUIT\n"), 800);
    sendCommand(QLatin1String(kObject3ServerName()), QStringLiteral("QUIT\n"), 800);

    auto terminateProc = [](QProcess* proc) {
        if (!proc || proc->state() == QProcess::NotRunning)
            return;
        proc->terminate();
        proc->waitForFinished(2000);
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    };

    terminateProc(object2Process);
    terminateProc(object3Process);
}