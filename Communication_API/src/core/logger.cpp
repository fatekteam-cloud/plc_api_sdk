#include "Logger.h"

Logger::Logger(QObject* parent)
    : QObject(parent)
{
}

Logger& Logger::instance()
{
    static Logger logger;
    return logger;
}

void Logger::setLogLevel(
    LogLevel level
    )
{
    currentLevel = level;
}

void Logger::enableFileLogging(
    const QString& filePath
    )
{
    QMutexLocker locker(&mutex);

    file.setFileName(filePath);

    if (file.open(QIODevice::Append | QIODevice::Text))
    {
        stream.setDevice(&file);
        fileLoggingEnabled = true;
    }
}

void Logger::disableFileLogging()
{
    QMutexLocker locker(&mutex);

    if (file.isOpen())
        file.close();

    fileLoggingEnabled = false;
}

QString Logger::levelToString(
    LogLevel level
    )
{
    switch (level)
    {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warning: return "WARNING";
    case LogLevel::Error: return "ERROR";
    case LogLevel::Critical: return "CRITICAL";
    }

    return "UNKNOWN";
}

void Logger::log(
    LogLevel level,
    const QString& message
    )
{
    if (level < currentLevel)
        return;

    QMutexLocker locker(&mutex);

    QString time =
        QDateTime::currentDateTime()
            .toString("yyyy-MM-dd hh:mm:ss.zzz");

    QString logLine =
        QString("[%1] [%2] %3")
            .arg(time, levelToString(level), message);

    if (fileLoggingEnabled)
    {
        stream << logLine << "\n";
        stream.flush();
    }

    emit logMessage(
        logLine,
        static_cast<int>(level)
        );
}
