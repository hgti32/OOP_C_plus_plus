#include "lab6_window.h"

#include "ipc.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFormLayout>
#include <QLabel>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMenuBar>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QFile>
#include <QFileInfo>
#include <QSpinBox>
#include <QStatusBar>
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
            "Лабораторна №6, варіант 0 (Ж=24, mod 4 = 0).\n\n"
            "1) Натисни «Виконати варіант 0».\n"
            "2) Введи nPoint, xMin, xMax, yMin, yMax.\n"
            "3) Lab6 сам запустить Object2 і Object3, передасть дані.\n\n"
            "Якщо Object2/Object3 порожні — ти просто відкрив їх окремо,\n"
            "спочатку керуй усім із цього вікна."),
        central);
    info->setWordWrap(true);
    layout->addWidget(info);

    auto* runBtn = new QPushButton(QStringLiteral("Виконати варіант 0"), central);
    connect(runBtn, &QPushButton::clicked, this, &Lab6Window::onRunVariant0);
    layout->addWidget(runBtn);

    setCentralWidget(central);

    auto* menu = menuBar()->addMenu(QStringLiteral("Робота"));
    menu->addAction(QStringLiteral("Варіант 0 (точки та графік)"), this, &Lab6Window::onRunVariant0);
    menu->addAction(QStringLiteral("Вихід"), this, &QWidget::close);
}

Lab6Window::~Lab6Window() {
    stopManagedProcesses();
}

void Lab6Window::closeEvent(QCloseEvent* event) {
    stopManagedProcesses();
    QMainWindow::closeEvent(event);
}

QStringList Lab6Window::executablePathCandidates(const QString& target) const {
    QStringList candidates;
    const QDir appDir(QCoreApplication::applicationDirPath());

#if defined(Q_OS_MACOS)
    // CMake MACOSX_BUNDLE: …/Lab_6/{Lab6,Object2}.app/Contents/MacOS/<exe>
    // НЕ ../X.app з MacOS — це потрапляє ВСЕРЕДИНУ Lab6.app/Contents/.
    candidates << appDir.absoluteFilePath(QStringLiteral("../../../%1.app/Contents/MacOS/%1").arg(target));

    QDir siblingBundles(QCoreApplication::applicationDirPath());
    if (siblingBundles.cd(QStringLiteral("../../.."))) // каталог Lab_6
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

bool Lab6Window::waitForServer(const QString& serverName, int timeoutMs) const {
    const int step = 150;
    int waited = 0;
    while (waited < timeoutMs) {
        QLocalSocket probe;
        probe.connectToServer(serverName);
        if (probe.waitForConnected(step)) {
            probe.disconnectFromServer();
            probe.waitForDisconnected(300);
            return true;
        }
        waited += step;
    }
    return false;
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

bool Lab6Window::launchProcess(QProcess*& proc, const QString& target) {
    const QString server = (target == QLatin1String("Object2")) ? QLatin1String(kObject2ServerName())
                                                                  : QLatin1String(kObject3ServerName());

    if (!proc)
        proc = new QProcess(this);
    else if (proc->state() != QProcess::NotRunning) {
        proc->kill();
        proc->waitForFinished(3000);
    }

    const QString path = executablePath(target);
    if (!QFile::exists(path)) {
        const QString tried = executablePathCandidates(target).join(QLatin1Char('\n'));
        QMessageBox::critical(
            this,
            QStringLiteral("Lab6"),
            QStringLiteral(
                "Не знайдено %1 (Lab6 має запустити його сам).\n\n"
                "Перевірені шляхи:\n%2\n\n"
                "Очікувана структура (поруч):\n"
                "…/Lab_6/Lab6.app\n"
                "…/Lab_6/Object2.app\n"
                "…/Lab_6/Object3.app\n\n"
                "Збірка:\n"
                "cmake --build cmake-build-debug --target Lab6 Object2 Object3")
                .arg(target, tried));
        return false;
    }

    proc->start(path, {});
    if (!proc->waitForStarted(8000)) {
        QMessageBox::critical(this, QStringLiteral("Lab6"), QStringLiteral("Не вдалося запустити %1").arg(target));
        return false;
    }

    if (!waitForServer(server, 8000))
        return false;

    QThread::msleep(200);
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

void Lab6Window::prepareFreshObjects() {
    sendCommand(QLatin1String(kObject2ServerName()), QStringLiteral("QUIT\n"), 400);
    sendCommand(QLatin1String(kObject3ServerName()), QStringLiteral("QUIT\n"), 400);

    auto terminateProc = [](QProcess* proc) {
        if (!proc || proc->state() == QProcess::NotRunning)
            return;
        proc->terminate();
        proc->waitForFinished(1500);
        if (proc->state() != QProcess::NotRunning)
            proc->kill();
    };

    terminateProc(object2Process);
    terminateProc(object3Process);

    QLocalServer::removeServer(QLatin1String(kObject2ServerName()));
    QLocalServer::removeServer(QLatin1String(kObject3ServerName()));
    QFile::remove(genAckFilePath());
    QFile::remove(plotAckFilePath());
    QThread::msleep(350);
}

bool Lab6Window::runRemoteCommand(const QString& serverName, const QString& command, const QString& ackFile,
                                  int timeoutMs) {
    QFile::remove(ackFile);
    const bool socketOk = sendCommand(serverName, command, timeoutMs);
    if (socketOk)
        return true;
    return waitAckFile(ackFile, timeoutMs);
}

bool Lab6Window::sendCommand(const QString& serverName, const QString& command, int timeoutMs) {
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
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted)
        return;

    prepareFreshObjects();

    if (!launchProcess(object2Process, QStringLiteral("Object2")))
        return;
    if (!launchProcess(object3Process, QStringLiteral("Object3")))
        return;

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
        QMessageBox::warning(
            this,
            QStringLiteral("Lab6"),
            QStringLiteral(
                "Object2 не згенерував точки (GEN не дійшов або таблиця порожня).\n\n"
                "Закрий усі Object2/Object3, запусти лише Lab6 і повтори.\n"
                "У Object2 зверху має з’явитись «Отримано GEN…», потім таблиця з x,y."));
        return;
    }

    const bool plotOk = runRemoteCommand(QLatin1String(kObject3ServerName()), QStringLiteral("PLOT\n"),
                                         plotAckFilePath(), 8000);
    if (!plotOk) {
        QMessageBox::warning(this, QStringLiteral("Lab6"), QStringLiteral("Object3 не виконав PLOT."));
        return;
    }

    statusBar()->showMessage(QStringLiteral("Готово: точки в Object2, графік у Object3."));
}

void Lab6Window::stopManagedProcesses() {
    sendCommand(QLatin1String(kObject2ServerName()), QStringLiteral("QUIT\n"), 500);
    sendCommand(QLatin1String(kObject3ServerName()), QStringLiteral("QUIT\n"), 500);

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