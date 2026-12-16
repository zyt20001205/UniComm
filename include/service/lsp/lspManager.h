#ifndef UNICOMM_LSPMANAGER_H
#define UNICOMM_LSPMANAGER_H

#include "lspService.h"

class LspManager final : public QObject {
    Q_OBJECT

public:
    explicit LspManager(QObject *parent = nullptr);

    ~LspManager() override;

    void shutdown();

    [[nodiscard]] QList<LspService *> serversGet() const;

    [[nodiscard]] static QString languageIdGet(const QUrl &documentUrl);

    [[nodiscard]] const LspService::Session *sessionGet(const QString &languageId, bool fallback = false) const;

    [[nodiscard]] const LspService::Session *sessionGet(const QUrl &documentUrl, bool fallback = false) const;

    void jsonNotification(const QString &method, const QJsonObject &params) const;

    [[nodiscard]] QFuture<QJsonObject> jsonRequest(const QUrl &documentUrl, const QString &method, const QJsonObject &params) const;

signals:
    void notificationDiagnostics(const QUrl &documentUrl, const QJsonArray &diagnostics);

private:
    void serverAdd(const LspService::Session &session);

    [[nodiscard]] LspService *serverGet(const QString &languageId) const;

    const LspService::Session m_default{};
    QHash<QString, LspService *> m_servers{};
};

#endif //UNICOMM_LSPMANAGER_H
