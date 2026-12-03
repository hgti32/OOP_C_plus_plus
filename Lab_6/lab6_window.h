#pragma once

#include <QMainWindow>

class QProcess;

class Lab6Window : public QMainWindow {
    Q_OBJECT

public:
    explicit Lab6Window(QWidget* parent = nullptr);
    ~Lab6Window() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void onRunVariant0();
    void stopManagedProcesses();
    void prepareFreshObjects();
    bool waitForServer(const QString& serverName, int timeoutMs) const;
    bool waitAckFile(const QString& path, int timeoutMs) const;

    QStringList executablePathCandidates(const QString& target) const;
    QString executablePath(const QString& target) const;
    bool launchProcess(QProcess*& proc, const QString& target);
    bool sendCommand(const QString& serverName, const QString& command, int timeoutMs = 3000);
    bool runRemoteCommand(const QString& serverName, const QString& command, const QString& ackFile,
                          int timeoutMs);
    static bool clipboardHasPointRows(const QString& clipText);

    QProcess* object2Process = nullptr;
    QProcess* object3Process = nullptr;
};