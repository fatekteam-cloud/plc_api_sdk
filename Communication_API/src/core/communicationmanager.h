#ifndef COMMUNICATIONMANAGER_H
#define COMMUNICATIONMANAGER_H

#pragma once

#include <QObject>
#include <QMap>
#include <QMutex>
#include <memory>
#include "ICommunicationClient.h"

class CommunicationManager : public QObject
{
    Q_OBJECT

public:
    static CommunicationManager& instance();

    // Client Management
    bool createClient(const QString& clientId, const QString& protocolType);
    bool removeClient(const QString& clientId);
    ICommunicationClient* getClient(const QString& clientId);
    QStringList getActiveClients() const;

    // Global Settings
    void setDefaultTimeout(int timeoutMs);
    void setDefaultRetries(int retries);
    void setDefaultProtocol(const QString& protocol);

    // Connection Management
    bool connectClient(const QString& clientId);
    void disconnectClient(const QString& clientId);
    void disconnectAllClients();

    // Read Operations
    QVariant read(const QString& clientId, const QString& address, const QString& dataType = "WORD");
    QList<QVariant> readMultiple(const QString& clientId, const QStringList& addresses, const QStringList& dataTypes);

    // Write Operations
    bool write(const QString& clientId, const QString& address, const QVariant& value, const QString& dataType = "WORD");
    bool writeMultiple(const QString& clientId, const QMap<QString, QVariant>& values, const QMap<QString, QString>& dataTypes);

    // Subscription Operations
    bool subscribe(const QString& clientId, const QString& address, std::function<void(QVariant)> callback, int intervalMs = 1000);
    void unsubscribe(const QString& clientId, const QString& address);

signals:
    void clientCreated(const QString& clientId);
    void clientRemoved(const QString& clientId);
    void clientConnected(const QString& clientId);
    void clientDisconnected(const QString& clientId);
    void clientError(const QString& clientId, const QString& error);
    void dataReceived(const QString& clientId, const QString& address, const QVariant& value);

private:
    explicit CommunicationManager(QObject* parent = nullptr);

    struct ClientInfo {
        std::unique_ptr<ICommunicationClient> client;
        QString protocolType;
        bool connected;
    };

    QMap<QString, ClientInfo> m_clients;
    QMutex m_mutex;

    int m_defaultTimeout = 3000;
    int m_defaultRetries = 3;
    QString m_defaultProtocol = "ModbusTCP";
};

#endif // COMMUNICATIONMANAGER_H
