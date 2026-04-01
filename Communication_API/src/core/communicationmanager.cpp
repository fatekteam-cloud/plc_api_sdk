#include "CommunicationManager.h"
#include "Logger.h"
#include "protocols/ModbusClient.h"
#include "protocols/FatekClient.h"
#include <QThread>

CommunicationManager::CommunicationManager(QObject* parent)
    : QObject(parent)
{
    Logger::instance().log(Logger::LogLevel::Info, "CommunicationManager initialized");
}

CommunicationManager& CommunicationManager::instance()
{
    static CommunicationManager instance;
    return instance;
}

bool CommunicationManager::createClient(const QString& clientId, const QString& protocolType)
{
    QMutexLocker locker(&m_mutex);

    if (m_clients.contains(clientId)) {
        Logger::instance().log(Logger::LogLevel::Warning,
                               QString("Client '%1' already exists").arg(clientId));
        return false;
    }

    std::unique_ptr<ICommunicationClient> client;

    if (protocolType == "ModbusTCP" || protocolType == "ModbusRTU") {
        client = std::make_unique<ModbusClient>();
    } else if (protocolType == "Fatek") {
        client = std::make_unique<FatekClient>();
    } else {
        Logger::instance().log(Logger::LogLevel::Error,
                               QString("Unknown protocol type: %1").arg(protocolType));
        return false;
    }

    // Configure client with default settings
    client->setTimeout(m_defaultTimeout);
    client->setRetries(m_defaultRetries);

    // Connect signals
    connect(client.get(), &ICommunicationClient::connected, this, [this, clientId]() {
        emit clientConnected(clientId);
        Logger::instance().log(Logger::LogLevel::Info,
                               QString("Client '%1' connected").arg(clientId));
    });

    connect(client.get(), &ICommunicationClient::disconnected, this, [this, clientId]() {
        emit clientDisconnected(clientId);
        Logger::instance().log(Logger::LogLevel::Info,
                               QString("Client '%1' disconnected").arg(clientId));
    });

    connect(client.get(), &ICommunicationClient::errorOccurred, this,
            [this, clientId](const QString& error) {
                emit clientError(clientId, error);
                Logger::instance().log(Logger::LogLevel::Error,
                                       QString("Client '%1' error: %2").arg(clientId, error));
            });

    connect(client.get(), &ICommunicationClient::dataReceived, this,
            [this, clientId](const QString& address, const QVariant& value) {
                emit dataReceived(clientId, address, value);
            });

    ClientInfo info;
    info.client = std::move(client);
    info.protocolType = protocolType;
    info.connected = false;

    m_clients[clientId] = std::move(info);

    emit clientCreated(clientId);
    Logger::instance().log(Logger::LogLevel::Info,
                           QString("Created client '%1' with protocol %2").arg(clientId, protocolType));

    return true;
}

// Implement other methods similarly...
