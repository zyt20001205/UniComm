#include "api/ui/webBridge.h"

#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QTcpServer>
#include <stdexcept>

#include "api/ui/web.h"

// public
UiWebBridge::UiWebBridge(const QUrl &source, const QStringList &names, const WebOptions &options, QObject *parent)
    : QObject(parent), m_source(source.toLocalFile()), m_names(names) {
    if (!m_source.isFile() || !m_source.isReadable() || m_source.isSymLink()) throw std::runtime_error("cannot read web page: " + m_source.filePath().toStdString());
    const auto suffix = m_source.suffix().toLower();
    if (suffix != "html" && suffix != "htm") throw std::runtime_error("expected an HTML file");

    if (!m_httpServer.route("/.*", QHttpServerRequest::Method::Get, this, &UiWebBridge::resourceHandle))
        throw std::runtime_error("failed to register web resources");
    if (!m_httpServer.route("/invoke", QHttpServerRequest::Method::Post, this, &UiWebBridge::invokeHandle))
        throw std::runtime_error("failed to register web handlers");

    auto *listener = new QTcpServer(&m_httpServer);
    if (!listener->listen(addressGet(options.lan), options.port)) throw std::runtime_error(listener->errorString().toStdString());
    if (!m_httpServer.bind(listener)) throw std::runtime_error("failed to bind web server");
    m_url = QUrl("http://" + listener->serverAddress().toString() + '/');
    if (listener->serverPort() != 80) m_url.setPort(listener->serverPort());
}

UiWebBridge::~UiWebBridge() {
    for (auto &[id, responder]: m_pending) responder.write(QHttpServerResponder::StatusCode::ServiceUnavailable);
}

void UiWebBridge::response(const int id, const QVariant &value, const QString &error) {
    auto pending = m_pending.extract(id);
    if (pending.empty()) return;
    if (!error.isEmpty()) {
        pending.mapped().write(error.toUtf8(), "text/plain; charset=utf-8", QHttpServerResponder::StatusCode::InternalServerError);
        return;
    }
    pending.mapped().write(QJsonValue::fromVariant(value).toJson(QJsonValue::JsonFormat::Compact), "application/json");
}

// private
QHostAddress UiWebBridge::addressGet(const bool lan) {
    if (!lan) return QHostAddress::LocalHost;

    const auto interfaces = QNetworkInterface::allInterfaces();
    for (const auto type: {QNetworkInterface::Wifi, QNetworkInterface::Ethernet}) {
        for (const auto &adapter: interfaces) {
            if (adapter.type() != type || !adapter.flags().testFlag(QNetworkInterface::IsRunning)) continue;
            for (const auto &entry: adapter.addressEntries()) {
                const auto ip = entry.ip();
                if (ip.protocol() == QAbstractSocket::IPv4Protocol && ip.isPrivateUse()) return ip;
            }
        }
    }
    throw std::runtime_error("no private IPv4 address on Wi-Fi or Ethernet");
}

bool UiWebBridge::accepts(const QHttpServerRequest &request) const {
    const auto headers = request.headers();
    if (headers.value("Host") != m_url.authority().toLatin1()) return false;
    return request.method() == QHttpServerRequest::Method::Get || headers.value("Origin") == m_url.adjusted(QUrl::RemovePath).toEncoded();
}

QHttpServerResponse UiWebBridge::resourceHandle(const QHttpServerRequest &request) const {
    if (!accepts(request)) return QHttpServerResponse::StatusCode::Forbidden;
    auto page = resourceGet(request.url().path());
    auto headers = page.headers();
    headers.append("Cache-Control", "no-store");
    headers.append("X-Frame-Options", "DENY");
    page.setHeaders(headers);
    return page;
}

QHttpServerResponse UiWebBridge::resourceGet(const QString &path) const {
    using StatusCode = QHttpServerResponse::StatusCode;
    if (path == "/handlers.js") {
        const auto names = QJsonDocument(QJsonArray::fromStringList(m_names)).toJson(QJsonDocument::Compact);
        QByteArray script = R"JS(
            globalThis.handlers = Object.create(null)
            for (const name of __NAMES__) {
                handlers[name] = async (...args) => {
                    if (args.some(arg => arg != null && !["boolean", "number", "string"].includes(typeof arg)))
                        throw new TypeError(name + " expects scalar arguments")
                    const response = await fetch("/invoke", {
                        method: "POST",
                        mode: "same-origin",
                        headers: { "Content-Type": "application/json" },
                        body: JSON.stringify({ name, args })
                    })
                    if (!response.ok) throw new Error((await response.text()) || "HTTP " + response.status)
                    return (await response.json()) ?? undefined
                }
            }
        )JS";
        return {"text/javascript; charset=utf-8", script.replace("__NAMES__", names)};
    }

    const auto name = path == "/" ? m_source.fileName() : path.sliced(1);
    if (name.contains(':') || name.contains('\\') || name.contains(QChar::Null)) return StatusCode::Forbidden;

    // check each component because Windows junctions can redirect a parent directory
    QFileInfo file(m_source.absolutePath());
    for (const auto &part: name.split('/')) {
        if (part.isEmpty() || part.startsWith('.')) return StatusCode::Forbidden;
        file.setFile(file.filePath() + '/' + part);
        if (file.isSymLink() || file.isJunction()) return StatusCode::Forbidden;
    }
    if (!file.isFile()) return StatusCode::NotFound;
    return QHttpServerResponse::fromFile(file.filePath());
}

void UiWebBridge::invokeHandle(const QHttpServerRequest &httpRequest, QHttpServerResponder &&responder) {
    using StatusCode = QHttpServerResponder::StatusCode;
    if (!accepts(httpRequest)) return responder.write(StatusCode::Forbidden);
    if (httpRequest.headers().value("Content-Type") != "application/json") return responder.write(StatusCode::UnsupportedMediaType);

    const auto message = QJsonDocument::fromJson(httpRequest.body()).object();
    if (!message["name"].isString() || !message["args"].isArray()) return responder.write(StatusCode::BadRequest);
    const auto name = message["name"].toString();
    if (!m_names.contains(name)) return responder.write(StatusCode::NotFound);
    const auto args = message["args"].toArray();
    for (const auto &arg: args) {
        if (arg.isObject() || arg.isArray()) return responder.write(StatusCode::BadRequest);
    }

    const int id = ++m_nextId;
    m_pending.emplace(id, std::move(responder));
    emit request(id, name, args.toVariantList());
}
