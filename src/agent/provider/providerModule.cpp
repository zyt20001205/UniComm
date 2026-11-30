#include "agent/provider/providerModule.h"

#include <QFile>
#include <QJsonDocument>

#include "agent/provider/baseProvider.h"
#include "agent/provider/openAIProvider.h"

ProviderModule::ProviderModule(const QJsonObject &providers, const QJsonObject &defaults, QObject *parent)
    : QObject(parent),
      m_providerConfigs(providers),
      m_default(defaults) {
}

void ProviderModule::initialize() {
    QFile file(":/config/api.json");
    if (!file.open(QIODevice::ReadOnly)) return;
    m_catalog = QJsonDocument::fromJson(file.readAll()).object();
    const auto providerConfigs = m_providerConfigs;
    for (auto iterator = providerConfigs.constBegin(); iterator != providerConfigs.constEnd(); ++iterator) {
        providerInsert(iterator.key(), iterator.value().toObject());
    }
}

void ProviderModule::apikeySet(const QString &provider, const QString &apikey) const {
    m_providers.value(provider)->apikeySet(apikey);
}

void ProviderModule::providerInsert(const QString &id, const QJsonObject &overrides) {
    if (m_providers.contains(id)) return;

    auto config = m_catalog.value(id).toObject();
    for (auto iterator = overrides.constBegin(); iterator != overrides.constEnd(); ++iterator) config[iterator.key()] = iterator.value();
    auto *provider = new OpenAIProvider(id, config, this); // NOLINT
    m_providerConfigs[id] = config;
    m_providers[id] = provider;

    connect(provider, &BaseProvider::apikeyChanged, this, [this, id](const QString &apikey) {
        m_apikeys.insert(id, apikey);
        emit providersChanged();
    });
    connect(provider, &BaseProvider::modelsChanged, this, &ProviderModule::providersChanged);
    connect(provider, &BaseProvider::modelsChanged, this, &ProviderModule::modelsChanged);
    emit providersChanged();
    provider->apikeyGet();
}

void ProviderModule::providerEdit(const QString &id, const QJsonObject &config) {
    m_providerConfigs[id] = config;

    auto *provider = m_providers.value(id);
    provider->configSet(config);
    emit providersChanged();
    provider->modelsGet();
}

void ProviderModule::providerModelsGet(const QString &id) const {
    m_providers.value(id)->modelsGet();
}

void ProviderModule::providerRemove(const QString &id) {
    auto *provider = m_providers.take(id);
    if (!provider) return;
    provider->disconnect(this);
    provider->apikeyRemove();
    provider->deleteLater();
    m_providerConfigs.remove(id);
    m_apikeys.remove(id);
    emit providersChanged();
}

void ProviderModule::defaultSet(const QJsonObject &defaults) {
    m_default = defaults;
    emit providersChanged();
}

BaseProvider *ProviderModule::providerGet(const QString &id) const {
    return m_providers.value(id);
}

QVariantList ProviderModule::providersGet() const {
    QVariantList providers;
    for (const auto &[id, provider]: m_providers.asKeyValueRange()) {
        const auto isDefault = [&](const QString &role, const QString &model) {
            const auto selection = m_default.value(role).toObject();
            return selection.value("provider").toString() == id && selection.value("model").toString() == model;
        };
        QVariantList models;
        for (const auto &model: provider->modelListGet()) {
            models.append(QVariantHash{
                {"id", model.id}, {"name", model.name}, {"contextWindow", model.contextWindow},
                {"maxOutputTokens", model.maxOutputTokens}, {"input", model.input},
                {"primary", isDefault("primary", model.id)}, {"subagent", isDefault("subagent", model.id)},
                {"vision", isDefault("vision", model.id)}
            });
        }
        const auto icon = QFile::exists(":/icon/" + id + ".svg") ? "qrc:/icon/" + id + ".svg" : "qrc:/icon/model.svg";
        providers.append(QVariantHash{
            {"id", id}, {"name", provider->nameGet()}, {"icon", QUrl(icon)}, {"apikey", m_apikeys.value(id)},
            {"baseUrl", provider->baseUrlGet()}, {"custom", !m_catalog.contains(id)},
            {"chatEndpoint", provider->chatEndpointGet()}, {"modelEndpoint", provider->modelEndpointGet()},
            {"config", m_providerConfigs.value(id).toObject()}, {"models", models}
        });
    }
    return providers;
}
