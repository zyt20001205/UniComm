#include "service/lsp/lspManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrl>

// public
LspManager::LspManager(QObject *parent)
    : QObject(parent) {
    const QDir rootDir(QCoreApplication::applicationDirPath());
    serverAdd(
        "lua",
        tr("Lua Language Server"),
        rootDir.absoluteFilePath("lua-language-server/bin/lua-language-server.exe"),
        {"--configpath", rootDir.absoluteFilePath("lua-language-server/meta/3rd/UniComm/.luarc.json")});
    serverAdd(
        "qml",
        tr("QML Language Server"),
        rootDir.absoluteFilePath("qmlls.exe"));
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

void LspManager::jsonRequest(const QString &method, const QJsonObject &params) const {
    const QJsonObject textDocument = params["textDocument"].toObject();
    const QUrl url(textDocument["uri"].toString());
    const QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();

    // ignores unsupported requests
    const auto it = m_session.constFind(suffix);
    if (it == m_session.cend() || !it->supportedRequests.contains(method)) return;
    it->server->jsonRequest(method, params);
}

void LspManager::jsonNotification(const QString &method, const QJsonObject &params) const {
    // workspace notification
    if (method.startsWith("workspace/")) {
        for (const auto &session: m_session) {
            session.server->jsonNotification(method, params);
        }
        return;
    }
    // file notification
    const QJsonObject textDocument = params["textDocument"].toObject();
    const QUrl url(textDocument["uri"].toString());
    const QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
    const auto it = m_session.find(suffix);
    if (it != m_session.end()) it.value().server->jsonNotification(method, params);
}

// private
void LspManager::serverAdd(const QString &suffix, const QString &name, const QString &process, const QStringList &arguments) {
    auto *server = new LspService(name, process, arguments, this);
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
    connect(server, &LspService::responseSemanticTokens, this, &LspManager::responseSemanticTokens);
    connect(server, &LspService::responseSignatureHelp, this, &LspManager::responseSignatureHelp);
    connect(server, &LspService::responseTypeDefinition, this, &LspManager::responseTypeDefinition);
    connect(server, &LspService::initialized, this, [this, suffix, server](const QJsonObject &params) { sessionAppend(suffix, server, params); });
    server->initialize();
}

void LspManager::sessionAppend(const QString &suffix, LspService *server, const QJsonObject &params) {
    Session session{};
    session.server = server;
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
    for (const auto &[method, provider]: documentRequests) {
        QJsonValue value = capabilities;
        const auto keys = QString::fromLatin1(provider).split('.');
        for (const auto &key: keys) value = value.toObject().value(key);
        if (value.toBool() || value.isObject()) session.supportedRequests.insert(method);
    }
    // 

    // completion trigger
    for (const auto &value: capabilities["completionProvider"].toObject()["triggerCharacters"].toArray()) {
        const auto trigger = value.toString();
        if (!trigger.isEmpty()) session.completionTrigger.insert(trigger.front());
    }
    // formatting trigger
    {
        const auto trigger = capabilities["documentOnTypeFormattingProvider"].toObject()["firstTriggerCharacter"].toString();
        if (!trigger.isEmpty()) session.formattingTrigger.insert(trigger.front());
    }
    // signature help trigger
    for (const auto &value: capabilities["signatureHelpProvider"].toObject()["triggerCharacters"].toArray()) {
        const auto trigger = value.toString();
        if (!trigger.isEmpty()) session.signatureHelpTrigger.insert(trigger.front());
    }
    m_session.insert(suffix.toLower(), std::move(session));
}
