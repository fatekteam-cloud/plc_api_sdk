#include "SettingsManager.h"
#include <QDir>
#include <QCoreApplication>

SettingsManager::SettingsManager(
    QObject* parent
    )
    : QObject(parent)
{}

SettingsManager& SettingsManager::instance()
{
    static SettingsManager instance;
    return instance;
}

QString SettingsManager::settingsFilePath()
{
    QString baseDir =QCoreApplication::applicationDirPath();
    QString configDir =baseDir + "/config";

    QDir dir(configDir);
    if (!dir.exists())
    {
        dir.mkpath(".");
    }

    return configDir + "/settings.ini";
}

void SettingsManager::initialize()
{
    QMutexLocker locker(&mutex);
    if (settings != nullptr)
        return;

    settings =new QSettings(settingsFilePath(),QSettings::IniFormat);
}

QVariant SettingsManager::getValue(const QString& key,const QVariant& defaultValue)
{
    QMutexLocker locker(&mutex);

    return settings->value(key, defaultValue);
}

void SettingsManager::setValue(const QString& key,const QVariant& value)
{
    QMutexLocker locker(&mutex);
    settings->setValue(key,value);
}

void SettingsManager::sync()
{
    QMutexLocker locker(&mutex);
    settings->sync();
}
