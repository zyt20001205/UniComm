#include "service/lsp/lspService.h"

#include <QJsonArray>
#include <QProcess>
#include <QTimer>
#include <utility>

#include "globals.h"
#include "core/globalManager.h"
#include "mainWindow/statusModule.h"
#include "util/uniCast.h"

// public
LspService::LspService(const Session &session, QObject *parent)
    : BaseService(session.name, parent),
      m_session(session),
      m_process(new QProcess(this)) {
    m_process->setProgram(m_session.program);
    m_process->setArguments(m_session.arguments);
    connect(this, &BaseService::changeStatus, this, [this] {
        if (statusGet() == Status::Running) return;
        auto *statusModule = g_globalManager->statusModuleGet();
        for (const auto &progress: std::as_const(m_progress)) statusModule->backgroundRemove(progress.taskId);
        m_progress.clear();
    });
    connect(m_process, &QProcess::readyRead, this, &LspService::parser);
    connect(m_process, &QProcess::errorOccurred, this, [this](const QProcess::ProcessError error) {
        if (statusGet() == Status::Error || error == QProcess::Crashed) return;
        detailSet(m_process->errorString().toHtmlEscaped());
        statusSet(Status::Error);
        m_requests.clear();
    });
    connect(m_process, &QProcess::finished, this, [this](const int exitCode, const QProcess::ExitStatus exitStatus) {
        if (statusGet() != Status::Error) {
            if (exitStatus == QProcess::NormalExit && exitCode == 0 && statusGet() == Status::Running) {
                statusSet(Status::Stopped);
            } else {
                detailSet(errorHandler(*m_process).toHtmlEscaped().replace('\n', "<br>"));
                statusSet(Status::Error);
            }
        }
        m_requests.clear();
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
        {"window", QJsonObject{{"workDoneProgress", true}}},
        {
            "textDocument", QJsonObject{
                {
                    "completion", QJsonObject{
                        {
                            "completionItem", QJsonObject{
                                {"snippetSupport", true},
                                {"documentationFormat", QJsonArray{"markdown", "plaintext"}},
                                {
                                    "resolveSupport", QJsonObject{
                                        {"properties", QJsonArray{"documentation", "detail", "additionalTextEdits"}}
                                    }
                                }
                            }
                        }
                    }
                },
                {"diagnostic", QJsonObject{}},
                {"documentSymbol", QJsonObject{{"hierarchicalDocumentSymbolSupport", true}}},
                {"hover", QJsonObject{{"contentFormat", QJsonArray{"markdown", "plaintext"}}}},
                {
                    "semanticTokens", QJsonObject{
                        {"requests", QJsonObject{{"full", true}}},
                        {"tokenTypes", tokenNames(QMetaEnum::fromType<LspTokenType::Value>())},
                        {"tokenModifiers", tokenNames(QMetaEnum::fromType<LspTokenModifiers::Value>())},
                        {"formats", QJsonArray{"relative"}}
                    }
                },
                {
                    "signatureHelp", QJsonObject{
                        {
                            "signatureInformation", QJsonObject{
                                {"activeParameterSupport", true},
                                {"documentationFormat", QJsonArray{"markdown", "plaintext"}},
                                {"parameterInformation", QJsonObject{{"labelOffsetSupport", true}}}
                            }
                        }
                    }
                }
            }
        }
    };

    statusSet(Status::Stopped);
    QEventLoop loop;
    connect(m_process, &QProcess::started, &loop, [this, &loop] {
        QJsonObject initializeParams{
            {"processId", QCoreApplication::applicationPid()},
            {"rootUri", uni_cast<LspUri>(g_workspaceUrl).value},
            {"capabilities", clientCapabilities}
        };
        if (!m_session.initializationOptions.isEmpty()) initializeParams.insert("initializationOptions", m_session.initializationOptions);
        jsonRequest("initialize", initializeParams).then(&loop, [this](const QJsonObject &response) {
            initializeResponse(response);
        });
    });
    connect(this, &BaseService::changeStatus, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, [this] {
        detailSet(tr("Initialization timed out"));
        statusSet(Status::Error);
        m_requests.clear();
    });
    m_process->start();
    if (statusGet() == Status::Stopped) loop.exec();
    if (statusGet() == Status::Error && m_process->state() != QProcess::NotRunning) m_process->kill();
}

void LspService::shutdown() {
    if (m_process->state() == QProcess::NotRunning) return;
    QEventLoop loop;
    connect(m_process, &QProcess::finished, &loop, &QEventLoop::quit);
    connect(m_process, &QProcess::errorOccurred, &loop, &QEventLoop::quit);
    QTimer::singleShot(3000, &loop, [this, &loop] {
        detailSet(tr("Shutdown timed out"));
        statusSet(Status::Error);
        m_requests.clear();
        loop.quit();
    });
    jsonRequest("shutdown").then(&loop, [this](const QJsonObject &response) {
        if (m_process->state() != QProcess::Running) return;
        if (response.contains("error")) statusSet(Status::Error);
        jsonNotification("exit");
        m_process->closeWriteChannel();
    });
    loop.exec();
    if (m_process->state() != QProcess::NotRunning) m_process->kill();
}

void LspService::jsonNotification(const QString &method, const QJsonValue &params) const {
    if (statusGet() != Status::Running && method != "initialized" && method != "exit") return;
    QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"method", method}
    };
    if (!params.isUndefined()) msg.insert("params", paramsNormalize(params));
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    m_process->write(header);
    m_process->write(data);
    // qDebug() << msg;
}

QFuture<QJsonObject> LspService::jsonRequest(const QString &method, const QJsonValue &params) {
    const bool lifecycle = method == "initialize" || method == "shutdown";
    if (m_process->state() != QProcess::Running) return {};
    if (!lifecycle && statusGet() != Status::Running) return {};
    if (!lifecycle && !m_session.supportedRequests.contains(method)) return {};

    const auto id = m_id++;
    auto &request = m_requests[id];
    request.method = method;
    request.promise.start();
    auto future = request.promise.future();
    QJsonObject msg = {
        {"jsonrpc", "2.0"},
        {"id", id},
        {"method", method}
    };
    if (!params.isUndefined()) msg.insert("params", paramsNormalize(params));
    const QByteArray data = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    const QByteArray header = "Content-Length: " + QByteArray::number(data.size()) + "\r\n\r\n";
    if (m_process->write(header + data) < 0) m_requests.clear();
    return future;
}

QJsonArray LspService::Session::semanticTokensMap(QJsonArray data) const {
    if (data.size() % 5 != 0) data = {};
    for (qsizetype i = 0; i < data.size(); i += 5) {
        data[i + 3] = tokenTypes.value(data.at(i + 3).toInt(-1), -1);
        int modifiers = 0;
        auto bits = static_cast<unsigned int>(data.at(i + 4).toInt());
        for (int bit = 0; bits != 0; ++bit, bits >>= 1) {
            if (bits & 1U) modifiers |= tokenModifiers.value(bit);
        }
        data[i + 4] = modifiers;
    }
    return data;
}

// private
QJsonValue LspService::paramsNormalize(const QJsonValue &params) {
    auto object = params.toObject();
    if (params["textDocument"]["uri"].isString()) {
        auto document = params["textDocument"].toObject();
        document["uri"] = uni_cast<LspUri>(QUrl(document.value("uri").toString())).value;
        object["textDocument"] = document;
    } else if (params["files"].isArray()) {
        auto files = params["files"].toArray();
        for (auto entry: files) {
            auto file = entry.toObject();
            for (const auto key: {"uri", "oldUri", "newUri"}) {
                if (file.contains(key)) file[key] = uni_cast<LspUri>(QUrl(file.value(key).toString())).value;
            }
            entry = file;
        }
        object["files"] = files;
    } else {
        return params;
    }
    return object;
}

void LspService::initializeResponse(const QJsonObject &response) {
    if (statusGet() != Status::Stopped) return;
    if (response.contains("error")) {
        detailSet(response["error"].toObject()["message"].toString().toHtmlEscaped());
        statusSet(Status::Error);
        return;
    }
    const auto result = response["result"].toObject();
    const auto serverInfo = result["serverInfo"].toObject();
    QString detail{};
    if (const auto name = serverInfo.value("name").toString(); !name.isEmpty()) {
        detail = QString("<b>%1</b><br>%2").arg(tr("Server:"), name.toHtmlEscaped());
        if (const auto version = serverInfo.value("version").toString(); !version.isEmpty())
            detail += QString("<br><b>%1</b><br>%2").arg(tr("Version:"), version.toHtmlEscaped());
    }
    const auto capabilities = result["capabilities"].toObject();
    capabilitiesSet(capabilities);
    QStringList providers{};
    for (const auto &[keyView, provider]: capabilities.asKeyValueRange()) {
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
    jsonNotification("initialized", QJsonObject{});
    statusSet(Status::Running);
}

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
                    const LspUri uri = params["uri"].toString();
                    const auto documentUrl = uni_cast<QUrl>(uri);
                    emit notificationDiagnostics(documentUrl, diagnostics);
                } else if (method == "$/hello") {
                    // hello notification
                    // qDebug() << json;
                } else if (method == "$/progress") {
                    progressNotification(params);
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
            auto node = m_requests.extract(json["id"].toInt(-1));
            if (node.empty()) continue;
            auto &request = node.mapped();
            eventAppend(request.method, !json.contains("error"), json);
            request.promise.addResult(json);
            request.promise.finish();
        } else {
            qDebug() << "unknown lsp pack";
            qDebug() << json;
        }
        if (m_buffer.size() == 0) break;
    }
}

void LspService::progressNotification(const QJsonObject &params) {
    if (statusGet() == Status::Error) return;
    const auto token = params.value("token");
    const auto value = params.value("value").toObject();
    const auto kind = value.value("kind").toString();
    const auto update = [&value](LspProgress &progress) {
        progress.message = value.value("message").toString(progress.message);
        progress.percentage = value.value("percentage").toInt(progress.percentage);
        return progress.message.isEmpty() ? progress.title : progress.title + " - " + progress.message;
    };

    auto *statusModule = g_globalManager->statusModuleGet();
    const auto it = m_progress.find(token);
    if (kind == "begin") {
        if (it != m_progress.end()) return;
        auto &progress = m_progress[token];
        progress.title = m_session.name + ": " + value.value("title").toString();
        const auto text = update(progress);
        progress.taskId = statusModule->backgroundAppend({.message = text, .percentage = progress.percentage});
    } else if (kind == "report") {
        if (it == m_progress.end()) return;
        const auto text = update(it.value());
        statusModule->backgroundRefresh(it->taskId, text, it->percentage);
    } else if (kind == "end") {
        if (it == m_progress.end()) return;
        const int taskId = it->taskId;
        m_progress.erase(it);
        statusModule->backgroundRemove(taskId);
    }
}

void LspService::capabilitiesSet(const QJsonObject &capabilities) {
    // document synchronization
    const auto sync = capabilities["textDocumentSync"];
    const auto change = sync.isObject() ? sync.toObject()["change"].toInt() : sync.toInt();
    m_session.syncKind = static_cast<LspTextDocumentSyncKind::Value>(change);
    // supported requests
    // https://microsoft.github.io/language-server-protocol/specifications/lsp/3.18/specification/
    static constexpr std::pair<const char *, const char *> documentRequests[] = {
        {"textDocument/codeAction", "codeActionProvider"},
        {"textDocument/codeLens", "codeLensProvider"},
        {"textDocument/colorPresentation", "colorProvider"},
        {"textDocument/completion", "completionProvider"},
        {"completionItem/resolve", "completionProvider.resolveProvider"},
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
    m_session.supportedRequests.clear();
    for (const auto &[method, provider]: documentRequests) {
        QJsonValue value = capabilities;
        const auto keys = QString::fromLatin1(provider).split('.');
        for (const auto &key: keys) value = value.toObject().value(key);
        if (value.toBool() || value.isObject()) m_session.supportedRequests.insert(method);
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
    m_session.completionTrigger = triggerSet(capabilities["completionProvider"].toObject()["triggerCharacters"].toArray());
    m_session.signatureHelpTrigger = triggerSet(capabilities["signatureHelpProvider"].toObject()["triggerCharacters"].toArray());
    const auto formatting = capabilities["documentOnTypeFormattingProvider"].toObject();
    auto characters = formatting["moreTriggerCharacter"].toArray();
    characters.prepend(formatting["firstTriggerCharacter"]);
    m_session.formattingTrigger = triggerSet(characters);
    // semantic token legend
    const auto legend = capabilities["semanticTokensProvider"].toObject()["legend"].toObject();
    m_session.tokenTypes = semanticTokensMap(legend["tokenTypes"].toArray(), QMetaEnum::fromType<LspTokenType::Value>(), -1);
    m_session.tokenModifiers = semanticTokensMap(legend["tokenModifiers"].toArray(), QMetaEnum::fromType<LspTokenModifiers::Value>(), 0);
}

QList<int> LspService::semanticTokensMap(const QJsonArray &names, const QMetaEnum &meta, const int fallback) {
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
        if (mapped == fallback)
            qDebug() << "unmapped semantic token:" << meta.scope() << name;
        values.append(mapped);
    }
    return values;
}
