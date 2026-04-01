#ifndef LOGGER_H
#define LOGGER_H

#pragma once

#include <QObject>
#include <QFile>
#include <QMutex>
#include <QTextStream>
#include <QDateTime>

class Logger : public QObject
{
    Q_OBJECT

public:

    enum class LogLevel
    {
        Trace,
        Debug,
        Info,
        Warning,
        Error,
        Critical
    };

    static Logger& instance();
    void setLogLevel(LogLevel level);
    void enableFileLogging(
        const QString& filePath
        );

    void disableFileLogging();
    void log(
        LogLevel level,
        const QString& message
        );

signals:

    void logMessage(
        QString message,
        int level
        );

private:

    explicit Logger(QObject* parent = nullptr);
    QString levelToString(
        LogLevel level
        );

private:

    QFile file;
    QTextStream stream;
    QMutex mutex;
    LogLevel currentLevel =
        LogLevel::Info;
    bool fileLoggingEnabled = false;
};
#endif //LOGGER_H
