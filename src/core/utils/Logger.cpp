#include "Logger.h"
#include <iostream>

namespace Core::Utils {

QFile* Logger::m_logFile = nullptr;
QMutex Logger::m_mutex;

void Logger::init(const QString& logFilePath) {
    if (m_logFile) return;

    m_logFile = new QFile(logFilePath);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        std::cerr << "Failed to open log file: " << logFilePath.toStdString() << std::endl;
        delete m_logFile;
        m_logFile = nullptr;
        return;
    }

    qInstallMessageHandler(Logger::messageHandler);
}

void Logger::messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg) {
    QMutexLocker locker(&m_mutex);

    QString txt;
    QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");

    switch (type) {
    case QtDebugMsg:
        txt = QString("[Debug] %1: %2").arg(time, msg);
        break;
    case QtInfoMsg:
        txt = QString("[Info] %1: %2").arg(time, msg);
        break;
    case QtWarningMsg:
        txt = QString("[Warning] %1: %2").arg(time, msg);
        break;
    case QtCriticalMsg:
        txt = QString("[Critical] %1: %2").arg(time, msg);
        break;
    case QtFatalMsg:
        txt = QString("[Fatal] %1: %2").arg(time, msg);
        break;
    }

    QFile outFile("app.log");
    if (m_logFile) {
        QTextStream ts(m_logFile);
        ts << txt << "\n";
        m_logFile->flush(); // Ensure written immediately for crash debugging
    }

    // Also print to stderr/stdout
    std::cerr << txt.toStdString() << std::endl;

    if (type == QtFatalMsg) {
        abort();
    }
}

} // namespace Core::Utils
