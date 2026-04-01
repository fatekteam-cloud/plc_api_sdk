#ifndef SETTINGSMANAGER_H
#define SETTINGSMANAGER_H

#pragma once

#include <QObject>
#include <QSettings>
#include <QMutex>
#include <QVariant>

class SettingsManager : public QObject
{
    Q_OBJECT

public:

    static SettingsManager& instance();
    void initialize();
    QVariant getValue(const QString& key,const QVariant& defaultValue = QVariant());
    void setValue(const QString& key,const QVariant& value);
    void sync();

private:

    explicit SettingsManager(QObject* parent = nullptr);
    QString settingsFilePath();

private:

    QSettings* settings = nullptr;
    QMutex mutex;
};

#endif// SETTINGSMANAGER_H
