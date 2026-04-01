#ifndef ICOMMUNICATIONCLIENT_H
#define ICOMMUNICATIONCLIENT_H

#pragma once

#include <QObject>
#include <QVariant>
#include <QString>
#include <functional>

class ICommunicationClient : public QObject
{
    Q_OBJECT

public:
    explicit ICommunicationClient(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~ICommunicationClient() = default;

    // Connection Management
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;

    // Read Operations
    virtual QVariant read(const QString& address, const QString& dataType = "WORD") = 0;
    virtual QList<QVariant> readMultiple(const QStringList& addresses, const QStringList& dataTypes) = 0;

    // Write Operations
    virtual bool write(const QString& address, const QVariant& value, const QString& dataType = "WORD") = 0;
    virtual bool writeMultiple(const QMap<QString, QVariant>& values, const QMap<QString, QString>& dataTypes) = 0;

    // Subscription Operations
    virtual bool subscribe(const QString& address, std::function<void(QVariant)> callback, int intervalMs = 1000) = 0;
    virtual void unsubscribe(const QString& address) = 0;
    virtual void unsubscribeAll() = 0;

    // Configuration
    virtual void setTimeout(int timeoutMs) = 0;
    virtual int getTimeout() const = 0;
    virtual void setRetries(int retries) = 0;
    virtual int getRetries() const = 0;

    // Status and Diagnostics
    virtual QString getLastError() const = 0;
    virtual QString getClientInfo() const = 0;

signals:
    void connected();
    void disconnected();
    void errorOccurred(const QString& error);
    void dataReceived(const QString& address, const QVariant& value);
    void connectionLost();
    void connectionRestored();
};

#endif // ICOMMUNICATIONCLIENT_H
