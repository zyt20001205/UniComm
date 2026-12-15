#ifndef UNICOMM_LSPMANAGER_H
#define UNICOMM_LSPMANAGER_H

#include "lspService.h"

class LspManager final : public QObject {
    Q_OBJECT

public:
    struct ServerConfig {
        QString languageId;
        QString name;
        QString program;
        QStringList arguments{};
        QJsonObject initializationOptions{};

        QString lineComment{};
        QString blockCommentStart{};
        QString blockCommentEnd{};
        QSet<QChar> braces{};
        QHash<QChar, QChar> closingPairs{
            {'"', '"'},
            {'\'', '\''},
            {'(', ')'},
            {'[', ']'},
            {'{', '}'}
        };
        QHash<QChar, QChar> surroundingPairs{closingPairs};
    };

    struct Session {
        ServerConfig config{};
        LspService *server{};
        QSet<QString> supportedRequests{};
        QList<int> tokenTypes{};
        QList<int> tokenModifiers{};
        QSet<QChar> completionTrigger{};
        QSet<QChar> signatureHelpTrigger{};
        QSet<QChar> formattingTrigger{};
    };

    explicit LspManager(QObject *parent = nullptr);

    ~LspManager() override;

    void shutdown();

    [[nodiscard]] QList<LspService *> serversGet() const;

    [[nodiscard]] static QString languageIdGet(const QUrl &documentUrl);

    [[nodiscard]] const Session *sessionGet(const QString &languageId, bool fallback = false) const;

    [[nodiscard]] const Session *sessionGet(const QUrl &documentUrl, bool fallback = false) const;

    void jsonRequest(const QString &method, const QJsonObject &params) const;

    void jsonNotification(const QString &method, const QJsonObject &params) const;

signals:
    void notificationDiagnostics(const QUrl &documentUrl, const QJsonArray &diagnostics);

    void responseCodeAction(const QUrl &documentUrl, const QJsonArray &result);

    void responseCompletion(const QUrl &documentUrl, const QJsonArray &items);

    void responseDefinition(const QUrl &documentUrl, const QJsonArray &ranges);

    void responseDocumentColor(const QUrl &documentUrl, const QJsonArray &result);

    void responseDocumentHighlight(const QUrl &documentUrl, const QJsonArray &result);

    void responseDocumentSymbol(const QUrl &documentUrl, const QJsonArray &result);

    void responseFoldingRange(const QUrl &documentUrl, const QJsonArray &result);

    void responseFormatting(const QUrl &documentUrl, const QJsonArray &edits);

    void responseHover(const QUrl &documentUrl, const QString &message);

    void responseImplementation(const QUrl &documentUrl, const QJsonArray &ranges);

    void responseOnTypeFormatting(const QUrl &documentUrl, const QJsonArray &edits);

    void responsePrepareRename(const QUrl &documentUrl, const QString &oldName);

    void responseRangeFormatting(const QUrl &documentUrl, const QJsonArray &edits);

    void responseReferences(const QUrl &documentUrl, const QJsonArray &ranges);

    void responseRename(const QUrl &documentUrl, const QJsonObject &workspaceEdit);

    void responseSemanticTokens(const QUrl &documentUrl, const QJsonArray &data);

    void responseSignatureHelp(const QUrl &documentUrl, const QJsonArray &signature);

    void responseTypeDefinition(const QUrl &documentUrl, const QJsonArray &ranges);

private:
    void serverAdd(const ServerConfig &config);

    void sessionUpdate(const QString &languageId, const QJsonObject &params);

    [[nodiscard]] static QList<int> semanticTokensMap(const QJsonArray &names, const QMetaEnum &meta, int fallback);

    void semanticTokensForward(const QString &languageId, const QUrl &documentUrl, QJsonArray data);

    const Session m_default{};
    QHash<QString, Session> m_session{};
};

#endif //UNICOMM_LSPMANAGER_H
