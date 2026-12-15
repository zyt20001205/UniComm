#include "service/lsp/lspService.h"

#include <QJsonArray>
#include <QProcess>
#include <QTimer>

#include "globals.h"
#include "types/lspTypes.h"
#include "util/uniCast.h"

// public
LspService::LspService(const QString &name, const QString &program, const QStringList &arguments, QObject *parent)
    : BaseService(name, parent),
      m_process(new QProcess(this)) {
    m_process->setProgram(program);
    m_process->setArguments(arguments);
    connect(m_process, &QProcess::readyRead, this, &LspService::parser);
    connect(m_process, &QProcess::errorOccurred, this, [this](const QProcess::ProcessError error) {
        if (statusGet() == Status::Error || error == QProcess::Crashed) return;
        detailSet(m_process->errorString().toHtmlEscaped());
        statusSet(Status::Error);
    });
    connect(m_process, &QProcess::finished, this, [this](const int exitCode, const QProcess::ExitStatus exitStatus) {
        if (statusGet() == Status::Error) return;
        if (exitStatus == QProcess::NormalExit && exitCode == 0 && statusGet() == Status::Running) {
            statusSet(Status::Stopped);
            return;
        }
        detailSet(errorHandler(*m_process).toHtmlEscaped().replace('\n', "<br>"));
        statusSet(Status::Error);
    });
}

void LspService::initialize() {
    const auto tokenNames = [](const QMetaEnum &meta) {
        QJsonArray names;
        for (int i = 0; i < meta.keyCount(); ++i) {
            auto name = QString::fromLatin1(meta.key(i));
            name.front() = name.front().toLower();
            names.append(name);
        }
        return names;
    };
    static const QJsonObject clientCapabilities{
        {"textDocument", QJsonObject{
            {"completion", QJsonObject{
                {"completionItem", QJsonObject{{"snippetSupport", true}}}
            }},
            {"semanticTokens", QJsonObject{
                {"requests", QJsonObject{{"full", true}}},
                {"tokenTypes", tokenNames(QMetaEnum::fromType<LspTokenType::Value>())},
                {"tokenModifiers", tokenNames(QMetaEnum::fromType<LspTokenModifiers::Value>())},
                {"formats", QJsonArray{"relative"}}
            }}
        }}
    };

    statusSet(Status::Stopped);
    QEventLoop loop;
    connect(m_process, &QProcess::started, &loop, [this] {
        const QJsonObject initializeParams{
            {"processId", QCoreApplication::applicationPid()},
            {"rootUri", g_workspaceUrl.toString()},
            {"capabilities", clientCapabilities}
        };
        jsonRequest("initialize", initializeParams);
    });
    connect(this, &LspService::initialized, &loop, [this] {
        jsonNotification("initialized", QJsonObject{});
        statusSet(Status::Running);
    });
    connect(this, &BaseService::changeStatus, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, [this] {
        detailSet(tr("Initialization timed out"));
        statusSet(Status::Error);
    });
    m_process->start();
    if (statusGet() == Status::Stopped) loop.exec();
    if (statusGet() == Status::Error && m_process->state() != QProcess::NotRunning) m_process->kill();
}

void LspService::shutdown() {
    if (m_process->state() == QProcess::NotRunning) return;
    QEventLoop loop;
    connect(this, &LspService::shutdowned, &loop, [this] {
        jsonNotification("exit");
    });
    connect(m_process, &QProcess::finished, &loop, &QEventLoop::quit);
    connect(m_process, &QProcess::errorOccurred, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, [this, &loop] {
        detailSet(tr("Shutdown timed out"));
        statusSet(Status::Error);
        loop.quit();
    });
    jsonRequest("shutdown");
    loop.exec();
    if (m_process->state() != QProcess::NotRunning) m_process->kill();
}

void LspService::jsonRequest(const QString &method, const QJsonValue &params) {
    const QJsonObject textDocument = params["textDocument"].toObject();
    const auto url = QUrl(textDocument["uri"].toString());
    m_methods.insert(m_id, method);
    m_urls.insert(m_id, url);
    QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"id", m_id},
        {"method", method}
    };
    if (!params.isUndefined()) msg.insert("params", params);
    // qDebug() << m_methods;
    m_id++;
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    m_process->write(header);
    m_process->write(data);
    // qDebug() << msg;
}

void LspService::jsonNotification(const QString &method, const QJsonValue &params) const {
    QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"method", method}
    };
    if (!params.isUndefined()) msg.insert("params", params);
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    m_process->write(header);
    m_process->write(data);
    // qDebug() << msg;
}

// private
void LspService::jsonResponse(const QJsonValue &id, const QJsonValue &result) const {
    const QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"id", id},
        {"result", result}
    };
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    m_process->write(header);
    m_process->write(data);
}

void LspService::jsonError(const QJsonValue &id, const int code, const QString &message) const {
    const QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"id", id},
        {
            "error", QJsonObject{
                {"code", code},
                {"message", message}
            }
        }
    };
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    m_process->write(header);
    m_process->write(data);
}

void LspService::parser() {
    // append to buffer
    m_buffer.append(m_process->readAllStandardOutput());
    while (true) {
        // extract header to get pack length
        const long long headerStartIndex = m_buffer.indexOf("Content-Length: ") + 16;
        const long long headerEndIndex = m_buffer.indexOf("\r\n\r\n");
        if (headerEndIndex == -1) break;
        const auto lengthBytes = m_buffer.mid(headerStartIndex, headerEndIndex - headerStartIndex);
        const auto length = lengthBytes.toInt();
        if (m_buffer.size() < headerEndIndex + 4 + length) break;
        const auto dataBytes = m_buffer.mid(headerEndIndex + 4, lengthBytes.toInt());
        const auto json = QJsonDocument::fromJson(dataBytes).object();
        // qDebug() << json;
        m_buffer.remove(0, headerEndIndex + 4 + length);
        if (json.contains("method")) {
            const auto method = json["method"].toString();
            const auto params = json["params"].toObject();
            // lsp request
            if (json.contains("id")) {
                const auto id = json["id"];
                if (method == "workspace/applyEdit") {
                    jsonResponse(id, QJsonObject{
                                     {"applied", false},
                                     {"failureReason", "Workspace edits are not supported."}
                                 });
                } else if (method == "window/workDoneProgress/create") {
                    jsonResponse(id, QJsonValue(QJsonValue::Null));
                } else {
                    jsonError(id, -32601, "Method not found");
                }
            }
            // lsp notification
            else {
                if (method == "textDocument/publishDiagnostics") {
                    // publish diagnostics notification
                    const auto diagnostics = params["diagnostics"].toArray();
                    const LUrl uri = params["uri"].toString();
                    const auto documentUrl = uni_cast<QUrl>(uri);
                    emit notificationDiagnostics(documentUrl, diagnostics);
                } else if (method == "$/hello") {
                    // hello notification
                    // qDebug() << json;
                } else if (method == "$/progress") {
                    // progress notification
                    // qDebug() << json;
                    // const auto params = json["params"].toObject();
                    // const auto token = params["token"].toInt();
                    // const auto value = params["value"].toObject();
                    // if (token == 2) {
                    //     const int percentage = value["percentage"].toInt(100);
                    //     m_progressDialog->setProperty("create2", percentage / 100.0);
                    // } else if (token == 3) {
                    //     const int percentage = value["percentage"].toInt(100);
                    //     m_progressDialog->setProperty("create3", percentage / 100.0);
                    // }
                } else if (method == "window/logMessage") {
                    // log message notification
                    // qDebug() << json;
                } else {
                    qDebug() << "unknown lsp pack";
                    qDebug() << json;
                }
            }
        } else if (json.contains("id")) {
            // lsp response
            const auto id = json["id"].toInt();
            const auto method = m_methods[id];
            const auto documentUrl = m_urls[id];
            m_methods.remove(id);
            m_urls.remove(id);
            const bool success = !json.contains("error");
            eventAppend(method, success, json);
            if (method == "initialize") {
                if (statusGet() != Status::Stopped) continue;
                if (!success) {
                    detailSet(json["error"].toObject()["message"].toString().toHtmlEscaped());
                    statusSet(Status::Error);
                    continue;
                }
                const auto result = json["result"].toObject();
                const auto serverInfo = result["serverInfo"].toObject();
                QString detail{};
                if (const auto name = serverInfo.value("name").toString(); !name.isEmpty()) {
                    detail = QString("<b>%1</b><br>%2").arg(tr("Server:"), name.toHtmlEscaped());
                    if (const auto version = serverInfo.value("version").toString(); !version.isEmpty())
                        detail += QString("<br><b>%1</b><br>%2").arg(tr("Version:"), version.toHtmlEscaped());
                }
                const auto capabilities = result["capabilities"].toObject();
                QStringList providers{};
                for (const auto &[keyView, provider] : capabilities.asKeyValueRange()) {
                    const auto key = keyView.toString();
                    if (!key.endsWith("Provider") || key == "workspaceSymbolProvider" || key == "executeCommandProvider") continue;
                    if (!provider.isObject() && !provider.toBool()) continue;
                    const auto options = provider.toObject();
                    auto triggers = options["triggerCharacters"].toArray();
                    if (key == "documentOnTypeFormattingProvider") {
                        triggers = options["moreTriggerCharacter"].toArray();
                        if (const auto first = options["firstTriggerCharacter"]; first.isString()) triggers.prepend(first);
                    }
                    auto line = key;
                    if (!triggers.isEmpty()) line += " " + QString::fromUtf8(QJsonDocument(triggers).toJson(QJsonDocument::Compact));
                    if (const auto retriggers = options["retriggerCharacters"].toArray(); !retriggers.isEmpty())
                        line += " retriggerCharacters " + QString::fromUtf8(QJsonDocument(retriggers).toJson(QJsonDocument::Compact));
                    providers.append(line.toHtmlEscaped());
                }
                if (!providers.isEmpty()) {
                    if (!detail.isEmpty()) detail += "<br><br>";
                    detail += QString("<b>%1</b><br>%2").arg(tr("Document capabilities"), providers.join("<br>"));
                }
                detailSet(detail);
                emit initialized(json);
            } else if (method == "shutdown") {
                if (!success) statusSet(Status::Error);
                emit shutdowned();
            } else if (method == "textDocument/codeAction") {
                // code action response
                // if (!json["result"].isArray()) return; // null result
                const auto result = json["result"].toArray();
                emit responseCodeAction(documentUrl, result);
            } else if (method == "textDocument/completion") {
                // completion response
                if (!success) continue;
                const auto result = json["result"];
                const auto items = result.isObject() ? result.toObject()["items"].toArray() : result.toArray();
                emit responseCompletion(documentUrl, items);
            } else if (method == "textDocument/definition") {
                // definition response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                emit responseDefinition(documentUrl, result);
            } else if (method == "textDocument/documentColor") {
                if (!success) continue;
                emit responseDocumentColor(documentUrl, json["result"].toArray());
            } else if (method == "textDocument/documentHighlight") {
                // document highlight response
                // if (!json["result"].isArray()) return; // null result
                const auto result = json["result"].toArray();
                emit responseDocumentHighlight(documentUrl, result);
            } else if (method == "textDocument/documentSymbol") {
                // document symbol response
                // if (!json["result"].isArray()) return; // null result
                const auto result = json["result"].toArray();
                emit responseDocumentSymbol(documentUrl, result);
            } else if (method == "textDocument/foldingRange") {
                // folding range response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                emit responseFoldingRange(documentUrl, result);
            } else if (method == "textDocument/formatting") {
                // formatting response
                if (!json["result"].isArray()) {
                    emit responseFormatting(documentUrl, QString());
                } else {
                    const auto result = json["result"].toArray();
                    const auto newText = result[0]["newText"].toString();
                    emit responseFormatting(documentUrl, newText);
                }
            } else if (method == "textDocument/hover") {
                // hover response
                if (!json["result"].isObject()) {
                    // null result
                    emit responseHover(documentUrl, QString());
                } else {
                    const auto result = json["result"].toObject();
                    const auto contents = result["contents"].toObject();
                    const auto value = contents["value"].toString();
                    emit responseHover(documentUrl, value);
                }
            } else if (method == "textDocument/implementation") {
                // implementation response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                emit responseImplementation(documentUrl, result);
            } else if (method == "textDocument/onTypeFormatting") {
                // on type formatting response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                const auto newText = result[0].toObject();
                emit responseOnTypeFormatting(documentUrl, newText);
            } else if (method == "textDocument/prepareRename") {
                if (!json["result"].isObject()) continue; // null result
                const auto result = json["result"].toObject();
                const auto oldName = result["placeholder"].toString();
                emit responsePrepareRename(documentUrl, oldName);
            } else if (method == "textDocument/rangeFormatting") {
                // range formatting response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                const auto newText = result[0]["newText"].toString();
                emit responseRangeFormatting(documentUrl, newText);
            } else if (method == "textDocument/references") {
                // references response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                emit responseReferences(documentUrl, result);
            } else if (method == "textDocument/rename") {
                // rename response
                if (!json["result"].isObject()) continue; // null result
                const auto workspaceEdit = json["result"].toObject();
                emit responseRename(documentUrl, workspaceEdit);
            } else if (method == "textDocument/semanticTokens/full") {
                // semanticTokens response
                const auto data = json["result"].toObject().value("data");
                if (data.isArray()) emit responseSemanticTokens(documentUrl, data.toArray());
            } else if (method == "textDocument/signatureHelp") {
                // signatureHelp response
                if (!json["result"].isObject()) continue; // null result
                const auto result = json["result"].toObject();
                const auto signatures = result["signatures"].toArray();
                emit responseSignatureHelp(documentUrl, signatures);
            } else if (method == "textDocument/typeDefinition") {
                // typeDefinition response
                if (!json["result"].isArray()) continue; // null result
                const auto result = json["result"].toArray();
                emit responseTypeDefinition(documentUrl, result);
            } else {
                qDebug() << "unknown lsp pack";
                qDebug() << json;
            }
        } else {
            qDebug() << "unknown lsp pack";
            qDebug() << json;
        }
        if (m_buffer.size() == 0) break;
    }
}
