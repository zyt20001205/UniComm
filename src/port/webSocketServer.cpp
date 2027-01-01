#include "port/webSocketServer.h"

#include <QFile>
#include <QSslCipher>
#include <QSslKey>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>

#include "port/module/ringBuffer.h"

// public
WebSocketServer::WebSocketServer(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
}

WebSocketServer::~WebSocketServer() {
    close();
}

PortType::Value WebSocketServer::type() {
    return PortType::WebSocketServer;
}

QJsonObject WebSocketServer::config() {
    return m_portConfig;
}

QVariantHash WebSocketServer::info() {
    QVariantHash infoHash = {
        {"status", m_webSocketServer && m_webSocketServer->isListening() ? "opened" : "closed"},
        {"localHost", m_portConfig["localHost"].toString()},
        {"localPort", m_portConfig["localPort"].toInt()},
        {"secure", m_portConfig["secure"].toBool()},
        {"caCertificate", m_portConfig["caCertificate"].toString()},
        {"certificate", m_portConfig["certificate"].toString()},
        {"privateKey", m_portConfig["privateKey"].toString()},
        {"hasPrivateKeyPassword", !m_portConfig["privateKeyPassword"].toString().isEmpty()},
        {"overflowPolicy", m_portConfig["overflowPolicy"].toInt()}
    };
    int index = 1;
    for (const auto &peerIp: m_peerHash.keys()) {
        const auto *peer = m_peerHash.value(peerIp);
        const auto buffer = m_bufferHash.value(peerIp);
        infoHash.insert("peer" + QString::number(index++), QVariantHash{
                            {"peerIp", peerIp},
                            {"peerAddress", peer->peerAddress().toString()},
                            {"peerPort", peer->peerPort()},
                            {"protocol", m_portConfig["secure"].toBool() ? peer->sslConfiguration().sessionCipher().protocolString() : QString{}},
                            {"cipher", m_portConfig["secure"].toBool() ? peer->sslConfiguration().sessionCipher().name() : QString{}},
                            {"used", buffer->used()},
                            {"capacity", m_portConfig["bufferSize"].toInt()}
                        });
    }
    return infoHash;
}

bool WebSocketServer::open() {
    if (m_webSocketServer == nullptr) {
        m_webSocketServer = new QWebSocketServer(m_portConfig["portName"].toString(),
                                                 m_portConfig["secure"].toBool() ? QWebSocketServer::SecureMode : QWebSocketServer::NonSecureMode, this);
        connect(m_webSocketServer, &QWebSocketServer::newConnection, this, &WebSocketServer::handleNewConnection);
        connect(m_webSocketServer, &QWebSocketServer::acceptError, this, &WebSocketServer::handleServerError);
        connect(m_webSocketServer, &QWebSocketServer::serverError, this, &WebSocketServer::handleServerError);
        connect(m_webSocketServer, &QWebSocketServer::sslErrorsOccurred, this, &WebSocketServer::handleSocketErrors);
    }
    if (m_webSocketServer->isListening()) return true;
    if (const auto exception = configure(); !exception.isEmpty()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "open failed: " + exception);
        emit refreshPort(m_portConfig["portName"].toString(), false);
        return false;
    }

    if (m_webSocketServer->listen(QHostAddress(m_portConfig["localHost"].toString()), m_portConfig["localPort"].toInt())) {
        emit refreshPort(m_portConfig["portName"].toString(), true);
        emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()),
                       QString("started on %1:%2").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt())));
        return true;
    }
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_webSocketServer->errorString()));
    emit refreshPort(m_portConfig["portName"].toString(), false);
    return false;
}

void WebSocketServer::close() {
    if (m_webSocketServer == nullptr) return;

    m_webSocketServer->close();
    for (const auto &buffer: m_bufferHash) buffer->close();
    const auto peers = m_peerHash.values();
    m_peerHash.clear();
    m_bufferHash.clear();
    for (auto *peer: peers) {
        if (peer == nullptr) continue;
        disconnect(peer, nullptr, this, nullptr);
        peer->close();
        peer->deleteLater();
    }
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void WebSocketServer::clear() {
    for (const auto &buffer: m_bufferHash) buffer->clear();
}

bool WebSocketServer::write(const QByteArray &txData, const QString &logFormat) {
    return write(txData, WebSocketMessageType::Binary, "", logFormat);
}

bool WebSocketServer::write(const QByteArray &txData, const WebSocketMessageType::Value messageType, const QString &peerIp, const QString &logFormat) {
    if (messageType != WebSocketMessageType::Text && messageType != WebSocketMessageType::Binary) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "invalid message type");
        return false;
    }
    if (messageType == WebSocketMessageType::Text && !txData.isValidUtf8()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "invalid UTF-8 text");
        return false;
    }
    if (m_webSocketServer == nullptr || !m_webSocketServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    const auto send = [this, &txData, messageType, &logFormat](QWebSocket *peer) {
        if (peer->state() != QAbstractSocket::ConnectedState) return false;
        const auto written = messageType == WebSocketMessageType::Text
                                 ? peer->sendTextMessage(QString::fromUtf8(txData))
                                 : peer->sendBinaryMessage(txData);
        if (written != txData.size()) {
            emit appendLog(LogType::Error, QString("[%1]").arg(peer->property("peerIp").toString()), "write failed");
            return false;
        }
        handleLog(LogType::Transmit, txData, peer->property("peerIp").toString(), logFormat);
        return true;
    };
    if (peerIp.isEmpty()) {
        bool status = true;
        for (auto *peer: m_peerHash) if (!send(peer)) status = false;
        return status;
    }
    const auto peer = m_peerHash.constFind(peerIp);
    if (peer == m_peerHash.constEnd()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
        return false;
    }
    return send(peer.value());
}

// protected
std::shared_ptr<RingBuffer> WebSocketServer::bufferGet(const QStringList &source) {
    if (source.isEmpty() && m_peerHash.isEmpty()) return {};
    if (!m_webSocketServer || !m_webSocketServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const auto peerIp = source.isEmpty() ? m_peerHash.constBegin().key() : source.first();
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer) emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
    return buffer;
}

// private
QString WebSocketServer::configure() {
    if (!m_portConfig["secure"].toBool()) return {};

    const auto certificate = m_portConfig["certificate"].toString();
    const auto privateKey = m_portConfig["privateKey"].toString();
    const auto password = m_portConfig["privateKeyPassword"].toString().toUtf8();
    if (certificate.isEmpty() || privateKey.isEmpty()) return "server certificate and private key are required";

    QFile certificateFile(QUrl(certificate).toLocalFile());
    if (!certificateFile.open(QIODevice::ReadOnly)) return "cannot open server certificate: " + certificateFile.errorString();
    const auto certificates = QSslCertificate::fromDevice(&certificateFile, QSsl::Pem);
    if (certificates.isEmpty()) return "server certificate invalid";

    QFile privateKeyFile(QUrl(privateKey).toLocalFile());
    if (!privateKeyFile.open(QIODevice::ReadOnly)) return "cannot open private key: " + privateKeyFile.errorString();
    const QSslKey key(&privateKeyFile, certificates.first().publicKey().algorithm(), QSsl::Pem, QSsl::PrivateKey, password);
    if (key.isNull()) return "private key invalid or password incorrect";

    auto configuration = QSslConfiguration::defaultConfiguration();
    configuration.setProtocol(QSsl::TlsV1_2OrLater);
    configuration.setLocalCertificateChain(certificates);
    configuration.setPrivateKey(key);
    configuration.setCaCertificates({});
    configuration.setPeerVerifyMode(QSslSocket::VerifyNone);
    const auto caCertificate = m_portConfig["caCertificate"].toString();
    if (!caCertificate.isEmpty()) {
        QFile file(QUrl(caCertificate).toLocalFile());
        if (!file.open(QIODevice::ReadOnly)) return "cannot open CA certificate: " + file.errorString();
        const auto authorities = QSslCertificate::fromDevice(&file, QSsl::Pem);
        if (authorities.isEmpty()) return "CA certificate invalid";
        configuration.setCaCertificates(authorities);
        configuration.setPeerVerifyMode(QSslSocket::VerifyPeer);
    }
    m_webSocketServer->setSslConfiguration(configuration);
    return {};
}

void WebSocketServer::handleStateChanged(QWebSocket *webSocketServerPeer, const QAbstractSocket::SocketState state) {
    const QString peerIp = webSocketServerPeer->property("peerIp").toString();
    QString message{};
    switch (state) {
        case QAbstractSocket::UnconnectedState: {
            const auto peer = m_peerHash.constFind(peerIp);
            if (peer == m_peerHash.constEnd() || peer.value() != webSocketServerPeer) {
                webSocketServerPeer->deleteLater();
                return;
            }
            message = QString("lost connection from %1 (close code %2)").arg(peerIp).arg(static_cast<int>(webSocketServerPeer->closeCode()));
            const auto reason = webSocketServerPeer->closeReason();
            if (!reason.isEmpty()) message += ": " + reason;
            m_peerHash.remove(peerIp);
            m_bufferHash.take(peerIp)->close();
            webSocketServerPeer->deleteLater();
        }
        break;
        case QAbstractSocket::ConnectedState:
            if (const auto previous = m_bufferHash.value(peerIp)) previous->close();
            m_peerHash.insert(peerIp, webSocketServerPeer);
            m_bufferHash.insert(peerIp, std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest));
            message = QString(m_portConfig["secure"].toBool() ? "accepts encrypted connection from %1" : "accepts connection from %1").arg(peerIp);
            break;
        case QAbstractSocket::ClosingState:
            message = QString("disconnecting from %1").arg(peerIp);
            break;
        default: return;
    }
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), message);
}

void WebSocketServer::handleNewConnection() {
    while (m_webSocketServer->hasPendingConnections()) {
        auto *peer = m_webSocketServer->nextPendingConnection();
        if (peer == nullptr) continue;
        peer->setParent(this);
        const QString peerIp = peer->peerAddress().toString() + ":" + QString::number(peer->peerPort());
        peer->setProperty("peerIp", peerIp);
        connect(peer, &QWebSocket::binaryMessageReceived, this, [this, peer](const QByteArray &rxData) { handleReadyRead(peer, rxData); });
        connect(peer, &QWebSocket::textMessageReceived, this, [this, peer](const QString &message) { handleReadyRead(peer, message.toUtf8()); });
        connect(peer, &QWebSocket::stateChanged, this, [this, peer](QAbstractSocket::SocketState state) { handleStateChanged(peer, state); });
        connect(peer, &QWebSocket::errorOccurred, this, [this, peer](QAbstractSocket::SocketError error) { handleSocketError(peer, error); });
        handleStateChanged(peer, peer->state());
    }
}

void WebSocketServer::handleReadyRead(QWebSocket *webSocketServerPeer, const QByteArray &rxData) {
    if (rxData.isEmpty()) return;
    const QString peerIp = webSocketServerPeer->property("peerIp").toString();
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer || m_peerHash.value(peerIp) != webSocketServerPeer) return;
    if (buffer->write(rxData) != rxData.size()) {
        if (buffer->isClosed()) return;
        emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), "buffer overflow");
        if (m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::Close) webSocketServerPeer->close();
        return;
    }
    handleLog(LogType::Receive, rxData, peerIp);
    emit readyRead({peerIp});
}

void WebSocketServer::handleServerError() {
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), m_webSocketServer->errorString());
}

void WebSocketServer::handleSocketError(const QWebSocket *webSocketServerPeer, const QAbstractSocket::SocketError error) {
    if (webSocketServerPeer == nullptr || error == QAbstractSocket::SocketTimeoutError) return;
    emit appendLog(LogType::Error, QString("[%1]").arg(webSocketServerPeer->property("peerIp").toString()), QString("error: %1").arg(webSocketServerPeer->errorString()));
}

void WebSocketServer::handleSocketErrors(const QSslSocket *webSocketServerPeer, const QList<QSslError> &errors) {
    const QString peerIp = webSocketServerPeer->peerAddress().toString() + ":" + QString::number(webSocketServerPeer->peerPort());
    for (const auto &error: errors) emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), error.errorString());
}

void WebSocketServer::handleLog(const LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat) {
    const auto prefix = QString("[%1:%2 %3 %4]").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt()),
                                                     type == LogType::Transmit ? "-&gt;" : "&lt;-", peerIp);
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
