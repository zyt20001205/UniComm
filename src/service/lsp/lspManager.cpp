#include "service/lsp/lspManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QMetaEnum>
#include <QUrl>
#include <utility>

#include "types/lspTypes.h"

// public
LspManager::LspManager(QObject *parent)
    : QObject(parent) {
    const QDir rootDir(QCoreApplication::applicationDirPath());
    serverAdd(ServerConfig{
        .languageId = "lua",
        .name = tr("Lua Language Server"),
        .program = rootDir.absoluteFilePath("lua-language-server/bin/lua-language-server.exe"),
        .arguments = {"--configpath", rootDir.absoluteFilePath("lua-language-server/meta/3rd/UniComm/.luarc.json")},
        .lineComment = "--",
        .blockCommentStart = "--[[",
        .blockCommentEnd = "]]",
        .braces = {'(', ')', '[', ']', '{', '}'}
    });
    serverAdd(ServerConfig{
        .languageId = "qml",
        .name = tr("QML Language Server"),
        .program = rootDir.absoluteFilePath("qmlls.exe"),
        .lineComment = "//",
        .blockCommentStart = "/*",
        .blockCommentEnd = "*/",
        .braces = {'(', ')', '[', ']', '{', '}'}
    });
    serverAdd(ServerConfig{
        .languageId = "html",
        .name = tr("HTML Language Server"),
        .program = rootDir.absoluteFilePath("nodejs/node.exe"),
        .arguments = {rootDir.absoluteFilePath("langservers/vscode-langservers-extracted/bin/vscode-html-language-server"), "--stdio"},
        .clientCapabilities = {
            {"textDocument", QJsonObject{
                {"completion", QJsonObject{
                    {"completionItem", QJsonObject{{"snippetSupport", true}}}
                }}
            }}
        },
        .blockCommentStart = "<!--",
        .blockCommentEnd = "-->",
        .braces = {'(', ')', '[', ']', '{', '}', '<', '>'}
    });
}

LspManager::~LspManager() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] lsp manager destructed").arg(timestamp);
}

void LspManager::shutdown() {
    for (const auto &session: m_session) {
        session.server->shutdown();
    }
}

QList<LspService *> LspManager::serversGet() const {
    return findChildren<LspService *>(Qt::FindDirectChildrenOnly);
}

QString LspManager::languageIdGet(const QUrl &documentUrl) {
    const auto suffix = QFileInfo(documentUrl.toLocalFile()).suffix().toLower();
    if (suffix == "htm") return "html";
    if (suffix == "md") return "markdown";
    if (suffix == "js" || suffix == "mjs" || suffix == "cjs") return "javascript";
    if (suffix == "ts" || suffix == "mts" || suffix == "cts") return "typescript";
    if (suffix == "ps1" || suffix == "psm1" || suffix == "psd1") return "powershell";
    return suffix;
}

const LspManager::Session *LspManager::sessionGet(const QString &languageId, const bool fallback) const {
    const auto it = m_session.constFind(languageId);
    if (it != m_session.cend()) return &it.value();
    return fallback ? &m_default : nullptr;
}

const LspManager::Session *LspManager::sessionGet(const QUrl &documentUrl, const bool fallback) const {
    return sessionGet(languageIdGet(documentUrl), fallback);
}

void LspManager::jsonRequest(const QString &method, const QJsonObject &params) const {
    const auto textDocument = params["textDocument"].toObject();
    const auto *session = sessionGet(QUrl(textDocument["uri"].toString()));
    if (!session || session->server->statusGet() != BaseService::Status::Running || !session->supportedRequests.contains(method)) return;
    if (session->config.languageId == "html" && method == "textDocument/semanticTokens/full") session->server->jsonRequest("html/semanticTokens", params);
    else session->server->jsonRequest(method, params);
}

void LspManager::jsonNotification(const QString &method, const QJsonObject &params) const {
    // workspace notification
    if (method.startsWith("workspace/")) {
        for (const auto &session: m_session) {
            if (session.server->statusGet() == BaseService::Status::Running) session.server->jsonNotification(method, params);
        }
        return;
    }
    // file notification
    const auto textDocument = params["textDocument"].toObject();
    const auto *session = sessionGet(QUrl(textDocument["uri"].toString()));
    if (session && session->server->statusGet() == BaseService::Status::Running) session->server->jsonNotification(method, params);
}

// private
void LspManager::serverAdd(const ServerConfig &config) {
    const auto &languageId = config.languageId;
    auto *server = new LspService(config.name, config.program, config.arguments, this);
    m_session.insert(languageId, Session{.config = config, .server = server});
    connect(server, &LspService::notificationDiagnostics, this, &LspManager::notificationDiagnostics);
    connect(server, &LspService::responseCodeAction, this, &LspManager::responseCodeAction);
    connect(server, &LspService::responseCompletion, this, &LspManager::responseCompletion);
    connect(server, &LspService::responseDefinition, this, &LspManager::responseDefinition);
    connect(server, &LspService::responseDocumentHighlight, this, &LspManager::responseDocumentHighlight);
    connect(server, &LspService::responseDocumentSymbol, this, &LspManager::responseDocumentSymbol);
    connect(server, &LspService::responseFoldingRange, this, &LspManager::responseFoldingRange);
    connect(server, &LspService::responseFormatting, this, &LspManager::responseFormatting);
    connect(server, &LspService::responseHover, this, &LspManager::responseHover);
    connect(server, &LspService::responseImplementation, this, &LspManager::responseImplementation);
    connect(server, &LspService::responseOnTypeFormatting, this, &LspManager::responseOnTypeFormatting);
    connect(server, &LspService::responsePrepareRename, this, &LspManager::responsePrepareRename);
    connect(server, &LspService::responseRangeFormatting, this, &LspManager::responseRangeFormatting);
    connect(server, &LspService::responseReferences, this, &LspManager::responseReferences);
    connect(server, &LspService::responseRename, this, &LspManager::responseRename);
    connect(server, &LspService::responseSemanticTokens, this, [this, languageId](const QUrl &documentUrl, const QJsonArray &data) {
        semanticTokensForward(languageId, documentUrl, data);
    });
    connect(server, &LspService::responseSignatureHelp, this, &LspManager::responseSignatureHelp);
    connect(server, &LspService::responseTypeDefinition, this, &LspManager::responseTypeDefinition);
    connect(server, &LspService::initialized, this, [this, languageId](const QJsonObject &params) {
        sessionUpdate(languageId, params);
    });
    connect(server, &LspService::mapSemanticTokens, this, [this, languageId](const QJsonArray &types, const QJsonArray &modifiers) {
        auto &session = m_session[languageId];
        session.tokenTypes = semanticTokensMap(types, QMetaEnum::fromType<LspTokenType::Value>(), -1);
        session.tokenModifiers = semanticTokensMap(modifiers, QMetaEnum::fromType<LspTokenModifiers::Value>(), 0);
        if (languageId == "html" && !types.isEmpty()) session.supportedRequests.insert("textDocument/semanticTokens/full");
    });
    server->initialize(languageId, config.clientCapabilities);
}

void LspManager::sessionUpdate(const QString &languageId, const QJsonObject &params) {
    auto &session = m_session[languageId];
    const auto result = params["result"].toObject();
    const auto capabilities = result["capabilities"].toObject();
    // supported requests
    // https://microsoft.github.io/language-server-protocol/specifications/lsp/3.18/specification/
    static constexpr std::pair<const char *, const char *> documentRequests[] = {
        {"textDocument/codeAction", "codeActionProvider"},
        {"textDocument/codeLens", "codeLensProvider"},
        {"textDocument/colorPresentation", "colorProvider"},
        {"textDocument/completion", "completionProvider"},
        {"textDocument/declaration", "declarationProvider"},
        {"textDocument/definition", "definitionProvider"},
        {"textDocument/diagnostic", "diagnosticProvider"},
        {"textDocument/documentColor", "colorProvider"},
        {"textDocument/documentHighlight", "documentHighlightProvider"},
        {"textDocument/documentLink", "documentLinkProvider"},
        {"textDocument/documentSymbol", "documentSymbolProvider"},
        {"textDocument/foldingRange", "foldingRangeProvider"},
        {"textDocument/formatting", "documentFormattingProvider"},
        {"textDocument/hover", "hoverProvider"},
        {"textDocument/implementation", "implementationProvider"},
        {"textDocument/inlayHint", "inlayHintProvider"},
        {"textDocument/inlineCompletion", "inlineCompletionProvider"},
        {"textDocument/inlineValue", "inlineValueProvider"},
        {"textDocument/linkedEditingRange", "linkedEditingRangeProvider"},
        {"textDocument/moniker", "monikerProvider"},
        {"textDocument/onTypeFormatting", "documentOnTypeFormattingProvider"},
        {"textDocument/prepareCallHierarchy", "callHierarchyProvider"},
        {"textDocument/prepareRename", "renameProvider.prepareProvider"},
        {"textDocument/prepareTypeHierarchy", "typeHierarchyProvider"},
        {"textDocument/rangeFormatting", "documentRangeFormattingProvider"},
        {"textDocument/rangesFormatting", "documentRangeFormattingProvider.rangesSupport"},
        {"textDocument/references", "referencesProvider"},
        {"textDocument/rename", "renameProvider"},
        {"textDocument/selectionRange", "selectionRangeProvider"},
        {"textDocument/semanticTokens/full", "semanticTokensProvider.full"},
        {"textDocument/semanticTokens/full/delta", "semanticTokensProvider.full.delta"},
        {"textDocument/semanticTokens/range", "semanticTokensProvider.range"},
        {"textDocument/signatureHelp", "signatureHelpProvider"},
        {"textDocument/typeDefinition", "typeDefinitionProvider"},
        {"textDocument/willSaveWaitUntil", "textDocumentSync.willSaveWaitUntil"}
    };
    session.supportedRequests.clear();
    for (const auto &[method, provider]: documentRequests) {
        QJsonValue value = capabilities;
        const auto keys = QString::fromLatin1(provider).split('.');
        for (const auto &key: keys) value = value.toObject().value(key);
        if (value.toBool() || value.isObject()) session.supportedRequests.insert(method);
    }
    // trigger characters
    const auto triggerSet = [](const QJsonArray &values) {
        QSet<QChar> chars;
        for (const auto &value: values) {
            const auto text = value.toString();
            if (text.size() == 1) chars.insert(text.front());
        }
        return chars;
    };
    session.completionTrigger = triggerSet(capabilities["completionProvider"].toObject()["triggerCharacters"].toArray());
    session.signatureHelpTrigger = triggerSet(capabilities["signatureHelpProvider"].toObject()["triggerCharacters"].toArray());
    const auto formatting = capabilities["documentOnTypeFormattingProvider"].toObject();
    auto characters = formatting["moreTriggerCharacter"].toArray();
    characters.prepend(formatting["firstTriggerCharacter"]);
    session.formattingTrigger = triggerSet(characters);
}

QList<int> LspManager::semanticTokensMap(const QJsonArray &names, const QMetaEnum &meta, const int fallback) {
    QList<int> values{};
    values.reserve(names.size());
    for (const auto &value: names) {
        const auto name = value.toString();
        int mapped = fallback;
        for (int i = 0; i < meta.keyCount(); ++i) {
            if (name.compare(QLatin1StringView(meta.key(i)), Qt::CaseInsensitive) != 0) continue;
            mapped = meta.value(i);
            break;
        }
        if (mapped == fallback) qDebug() << "unmapped semantic token:" << meta.scope() << name;
        values.append(mapped);
    }
    return values;
}

void LspManager::semanticTokensForward(const QString &languageId, const QUrl &documentUrl, QJsonArray data) {
    const auto it = m_session.constFind(languageId);
    if (it == m_session.cend()) return;
    if (data.size() % 5 != 0) data = {};
    for (qsizetype i = 0; i < data.size(); i += 5) {
        data[i + 3] = it->tokenTypes.value(data.at(i + 3).toInt(-1), -1);
        int modifiers = 0;
        auto bits = static_cast<unsigned int>(data.at(i + 4).toInt());
        for (int bit = 0; bits != 0; ++bit, bits >>= 1) {
            if (bits & 1U) modifiers |= it->tokenModifiers.value(bit);
        }
        data[i + 4] = modifiers;
    }
    emit responseSemanticTokens(documentUrl, data);
}
