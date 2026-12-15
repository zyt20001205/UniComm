#include "service/lsp/lspManager.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonObject>
#include <QUrl>
#include <utility>

// public
LspManager::LspManager(QObject *parent)
    : QObject(parent) {
    const QDir rootDir(QCoreApplication::applicationDirPath());
    serverAdd(LspService::Session{
        .languageId = "lua",
        .name = tr("Lua Language Server"),
        .program = rootDir.absoluteFilePath("lua-language-server/bin/lua-language-server.exe"),
        .arguments = {"--configpath", rootDir.absoluteFilePath("lua-language-server/meta/3rd/UniComm/.luarc.json")},
        .lineComment = "--",
        .blockCommentStart = "--[[",
        .blockCommentEnd = "]]",
        .braces = {'(', ')', '[', ']', '{', '}'}
    });
    serverAdd(LspService::Session{
        .languageId = "html",
        .name = tr("HTML Language Server"),
        .program = rootDir.absoluteFilePath("nodejs/node.exe"),
        .arguments = {rootDir.absoluteFilePath("langservers/vscode-langservers-extracted/bin/vscode-html-language-server"), "--stdio"},
        .initializationOptions = {{"provideFormatter", true}},
        .blockCommentStart = "<!--",
        .blockCommentEnd = "-->",
        .braces = {'(', ')', '[', ']', '{', '}', '<', '>'}
    });
    serverAdd(LspService::Session{
        .languageId = "typescript",
        .name = tr("TypeScript Language Server"),
        .program = rootDir.absoluteFilePath("langservers/typescript/lib/tsc.exe"),
        .arguments = {"--lsp", "--stdio"},
        .lineComment = "//",
        .blockCommentStart = "/*",
        .blockCommentEnd = "*/",
        .braces = {'(', ')', '[', ']', '{', '}'}
    });
}

LspManager::~LspManager() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] Lsp manager destructed").arg(timestamp);
}

void LspManager::shutdown() {
    for (auto *server: std::as_const(m_servers)) {
        server->shutdown();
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

const LspService::Session *LspManager::sessionGet(const QString &languageId, const bool fallback) const {
    if (const auto *server = serverGet(languageId)) return &server->sessionGet();
    return fallback ? &m_default : nullptr;
}

const LspService::Session *LspManager::sessionGet(const QUrl &documentUrl, const bool fallback) const {
    return sessionGet(languageIdGet(documentUrl), fallback);
}

void LspManager::jsonRequest(const QString &method, const QJsonObject &params) const {
    const QUrl documentUrl(params["textDocument"]["uri"].toString());
    if (auto *server = serverGet(languageIdGet(documentUrl))) server->jsonRequest(method, params);
}

void LspManager::jsonNotification(const QString &method, const QJsonObject &params) const {
    // workspace notification
    if (method.startsWith("workspace/")) {
        for (const auto *server: m_servers) server->jsonNotification(method, params);
        return;
    }
    // file notification
    const QUrl documentUrl(params["textDocument"]["uri"].toString());
    if (const auto *server = serverGet(languageIdGet(documentUrl))) server->jsonNotification(method, params);
}

// private
void LspManager::serverAdd(const LspService::Session &session) {
    auto *server = new LspService(session, this);
    m_servers.insert(session.languageId, server);
    connect(server, &LspService::notificationDiagnostics, this, &LspManager::notificationDiagnostics);
    connect(server, &LspService::responseCodeAction, this, &LspManager::responseCodeAction);
    connect(server, &LspService::responseCompletion, this, &LspManager::responseCompletion);
    connect(server, &LspService::responseDefinition, this, &LspManager::responseDefinition);
    connect(server, &LspService::responseDocumentColor, this, &LspManager::responseDocumentColor);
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
    server->initialize();
}

LspService *LspManager::serverGet(const QString &languageId) const {
    // JavaScript and TypeScript share one server but keep their own didOpen language IDs.
    return m_servers.value(languageId == "javascript" ? QStringLiteral("typescript") : languageId);
}
