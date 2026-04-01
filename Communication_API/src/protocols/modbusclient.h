#ifndef MODBUSCLIENT_H
#define MODBUSCLIENT_H

#pragma once

#include "../core/ICommunicationClient.h"
#include <QModbusTcpClient>
#include <QModbusRtuSerialMaster>
#include <QTimer>

class ModbusClient : public ICommunicationClient
{
    Q_OBJECT

public:
    explicit ModbusClient(QObject* parent = nullptr);
    ~ModbusClient() override;

    // ICommunicationClient interface
    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;

    QVariant read(const QString& address, const QString& dataType = "WORD") override;
    QList<QVariant> readMultiple(const QStringList& addresses, const QStringList& dataTypes) override;

    bool write(const QString& address, const QVariant& value, const QString& dataType = "WORD") override;
    bool writeMultiple(const QMap<QString, QVariant>& values, const QMap<QString, QString>& dataTypes) override;

    bool subscribe(const QString& address, std::function<void(QVariant)> callback, int intervalMs = 1000) override;
    void unsubscribe(const QString& address) override;
    void unsubscribeAll() override;

    void setTimeout(int timeoutMs) override;
    int getTimeout() const override;
    void setRetries(int retries) override;
    int getRetries() const override;

    QString getLastError() const override;
    QString getClientInfo() const override;

    // Modbus specific configuration
    void setServerAddress(int serverAddress);
    void setConnectionParameters(const QString& ipAddress, int port);

private:
    QModbusClient* m_modbusClient;
    QTimer* m_reconnectTimer;
    QMap<QString, std::function<void(QVariant)>> m_subscriptions;
    QMap<QString, QTimer*> m_subscriptionTimers;

    QString m_ipAddress;
    int m_port;
    int m_serverAddress;
    int m_timeout;
    int m_retries;
    QString m_lastError;
    bool m_connected;

    QModbusDataUnit::RegisterType addressToRegisterType(const QString& address);
    int addressToRegisterNumber(const QString& address);
    QVariant convertModbusData(const QModbusDataUnit& data, const QString& dataType);
    bool executeModbusRequest(QModbusDataUnit& dataUnit);

private slots:
    void onErrorOccurred(QModbusDevice::Error error);
    void onReconnectTimeout();
    void onSubscriptionTimeout(const QString& address);
};

#endif // MODBUSCLIENT_H
