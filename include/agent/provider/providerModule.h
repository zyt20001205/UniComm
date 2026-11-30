#ifndef UNICOMM_PROVIDERMODULE_H
#define UNICOMM_PROVIDERMODULE_H

#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QVariantList>

class BaseProvider;
class OpenAIProvider;

class ProviderModule final : public QObject {
    Q_OBJECT

public:
    explicit ProviderModule(const QJsonObject &providers, const QJsonObject &defaults, QObject *parent = nullptr);

    ~ProviderModule() override = default;

    void initialize();

    void apikeySet(const QString &provider, const QString &apikey) const;

    void providerInsert(const QString &id, const QJsonObject &overrides);

    void providerEdit(const QString &id, const QJsonObject &config);

    void providerModelsGet(const QString &id) const;

    void providerRemove(const QString &id);

    void defaultSet(const QJsonObject &defaults);

    [[nodiscard]] BaseProvider *providerGet(const QString &id) const;

    [[nodiscard]] bool providerExists(const QString &id) const {
        return m_providers.contains(id);
    }

    [[nodiscard]] QVariantList providersGet() const;

signals:
    void providersChanged();

    void modelsChanged();

private:
    QJsonObject m_catalog{};
    QJsonObject m_providerConfigs{};
    QJsonObject m_default{};
    QHash<QString, QString> m_apikeys;
    QMap<QString, OpenAIProvider *> m_providers;
};

#endif //UNICOMM_PROVIDERMODULE_H
