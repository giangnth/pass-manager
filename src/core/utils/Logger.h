#ifndef LOGGER_H
#define LOGGER_H

#include <QString>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QMutex>

namespace Core::Utils {

class Logger {
public:
    static void init(const QString& logFilePath = "app.log");
    static void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg);

private:
    static QFile* m_logFile;
    static QMutex m_mutex;
};

} // namespace Core::Utils

#endif // LOGGER_H
