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
        .languageId = "css",
        .name = tr("CSS Language Server"),
        .program = rootDir.absoluteFilePath("nodejs/node.exe"),
        .arguments = {rootDir.absoluteFilePath("langservers/vscode-langservers-extracted/bin/vscode-css-language-server"), "--stdio"},
        .initializationOptions = {{"provideFormatter", true}},
        .blockCommentStart = "/*",
        .blockCommentEnd = "*/",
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
        .languageId = "json",
        .name = tr("JSON Language Server"),
        .program = rootDir.absoluteFilePath("nodejs/node.exe"),
        .arguments = {rootDir.absoluteFilePath("langservers/vscode-langservers-extracted/bin/vscode-json-language-server"), "--stdio"},
        .initializationOptions = {{"provideFormatter", true}},
        .braces = {'[', ']', '{', '}'}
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

QFuture<QJsonObject> LspManager::jsonRequest(const QUrl &documentUrl, const QString &method, const QJsonObject &params) const {
    if (auto *server = serverGet(languageIdGet(documentUrl))) return server->jsonRequest(method, params);
    return {};
}

// private
void LspManager::serverAdd(const LspService::Session &session) {
    auto *server = new LspService(session, this);
    m_servers.insert(session.languageId, server);
    connect(server, &LspService::notificationDiagnostics, this, &LspManager::notificationDiagnostics);
    server->initialize();
}

LspService *LspManager::serverGet(const QString &languageId) const {
    // Shared servers keep each document's language ID in didOpen.
    if (languageId == "javascript") return m_servers.value("typescript");
    if (languageId == "jsonc") return m_servers.value("json");
    if (languageId == "scss" || languageId == "less") return m_servers.value("css");
    return m_servers.value(languageId);
}
