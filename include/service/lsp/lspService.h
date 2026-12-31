#ifndef UNICOMM_LSPSERVICE_H
#define UNICOMM_LSPSERVICE_H

#include <QFuture>
#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QPromise>
#include <QSet>
#include <unordered_map>

#include "service/baseService.h"
#include "types/lspTypes.h"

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

        LspTextDocumentSyncKind::Value syncKind{};
        QSet<QString> supportedRequests{};

        QSet<QChar> completionTrigger{};
        QSet<QChar> signatureHelpTrigger{};
        QSet<QChar> formattingTrigger{};

        QList<int> tokenTypes{};
        QList<int> tokenModifiers{};

        [[nodiscard]] QJsonArray semanticTokensMap(QJsonArray data) const;
    };

    explicit LspService(const Session &session, QObject *parent = nullptr);

    [[nodiscard]] const Session &sessionGet() const {
        return m_session;
    }

    void initialize();

    void shutdown();

    void jsonNotification(const QString &method, const QJsonValue &params = QJsonValue::Undefined) const;

    [[nodiscard]] QFuture<QJsonObject> jsonRequest(const QString &method, const QJsonValue &params = QJsonValue::Undefined);

signals:
    void notificationDiagnostics(const QUrl &documentUrl, const QJsonArray &diagnostics);

private:
    struct LspRequest {
        QString method;
        QPromise<QJsonObject> promise{};
    };

    struct LspProgress {
        int taskId{-1};
        QString title{};
        QString message{};
        int percentage{-1};
    };

    [[nodiscard]] static QJsonValue paramsNormalize(const QJsonValue &params);

    void initializeResponse(const QJsonObject &response);

    void jsonResponse(const QJsonValue &id, const QJsonValue &result) const;

    void jsonError(const QJsonValue &id, int code, const QString &message) const;

    void parser();

    void progressNotification(const QJsonObject &params);

    void capabilitiesSet(const QJsonObject &capabilities);

    [[nodiscard]] static QList<int> semanticTokensMap(const QJsonArray &names, const QMetaEnum &meta, int fallback);

    Session m_session;
    QProcess *m_process{};
    QByteArray m_buffer{};
    int m_id{0};
    std::unordered_map<int, LspRequest> m_requests{};
    QHash<QJsonValue, LspProgress> m_progress{};
};

#endif //UNICOMM_LSPSERVICE_H
