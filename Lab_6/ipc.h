#pragma once

#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QString>

// Імена локальних сокетів (обмін повідомленнями між Lab6, Object2, Object3).
inline const char* kObject2ServerName() { return "oop_kpi_lab6_object2"; }
inline const char* kObject3ServerName() { return "oop_kpi_lab6_object3"; }

inline QString clipboardDataMimeHint() { return QStringLiteral("OOP_LAB6_V0_XY"); }

// Дублювання ACK у файл (на macOS QLocalSocket інколи не повертає OK клієнту).
inline QString genAckFilePath() {
    return QDir::temp().absoluteFilePath(QStringLiteral("oop_kpi_lab6_gen_ok"));
}
inline QString plotAckFilePath() {
    return QDir::temp().absoluteFilePath(QStringLiteral("oop_kpi_lab6_plot_ok"));
}

inline void writeAckFile(const QString& path) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write("OK");
}