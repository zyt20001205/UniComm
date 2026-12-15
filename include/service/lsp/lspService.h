#ifndef UNICOMM_LSPSERVICE_H
#define UNICOMM_LSPSERVICE_H

#include <QJsonObject>
#include <QJsonValue>
#include <QSet>
#include <QUrl>

#include "service/baseService.h"

class QProcess;

class LspService final : public BaseService {
    Q_OBJECT

public:
    struct Session {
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

        QSet<QString> supportedRequests{};
        QList<int> tokenTypes{};
        QList<int> tokenModifiers{};
        QSet<QChar> completionTrigger{};
        QSet<QChar> signatureHelpTrigger{};
        QSet<QChar> formattingTrigger{};
    };

    explicit LspService(const Session &session, QObject *parent = nullptr);

    [[nodiscard]] const Session &sessionGet() const {
        return m_session;
    }

    void initialize();

    void shutdown();

    void jsonRequest(const QString &method, const QJsonValue &params = QJsonValue::Undefined);

    void jsonNotification(const QString &method, const QJsonValue &params = QJsonValue::Undefined) const;

signals:
    void initialized(const QJsonObject &params);

    void shutdowned();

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
    void jsonResponse(const QJsonValue &id, const QJsonValue &result) const;

    void jsonError(const QJsonValue &id, int code, const QString &message) const;

    void parser();

    void capabilitiesSet(const QJsonObject &capabilities);

    [[nodiscard]] static QList<int> semanticTokensMap(const QJsonArray &names, const QMetaEnum &meta, int fallback);

    void semanticTokensForward(const QUrl &documentUrl, QJsonArray data);

    Session m_session;
    QProcess *m_process{};
    QByteArray m_buffer{};
    int m_id{0};
    QHash<int, QString> m_methods{};
    QHash<int, QUrl> m_urls{};
};

#endif //UNICOMM_LSPSERVICE_H
