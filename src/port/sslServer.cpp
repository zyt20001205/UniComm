#include "port/sslServer.h"

#include <QFile>
#include <QSslCipher>
#include <QSslKey>
#include <QSslServer>
#include <QSslSocket>
#include <QTcpServer>
#include <QUrl>

#include "port/module/ringBuffer.h"

// public
SslServer::SslServer(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
}

SslServer::~SslServer() {
    close();
}

PortType::Value SslServer::type() {
    return PortType::SslServer;
}

QJsonObject SslServer::config() {
    return m_portConfig;
}

QVariantHash SslServer::info() {
    QVariantHash infoHash = {
        {"status", m_sslServer && m_sslServer->isListening() ? "opened" : "closed"},
        {"localHost", m_portConfig["localHost"].toString()},
        {"localPort", m_portConfig["localPort"].toInt()},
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
                            {"protocol", peer->isEncrypted() ? peer->sessionCipher().protocolString() : QString{}},
                            {"cipher", peer->isEncrypted() ? peer->sessionCipher().name() : QString{}},
                            {"used", buffer->used()},
                            {"capacity", m_portConfig["bufferSize"].toInt()}
                        });
    }
    return infoHash;
}

bool SslServer::open() {
    if (m_sslServer == nullptr) {
        m_sslServer = new QSslServer(this);
        connect(m_sslServer, &QTcpServer::pendingConnectionAvailable, this, &SslServer::handleNewConnection);
        connect(m_sslServer, &QTcpServer::acceptError, this, &SslServer::handleServerError);
        connect(m_sslServer, &QSslServer::errorOccurred, this, &SslServer::handleSocketError);
        connect(m_sslServer, &QSslServer::sslErrors, this, &SslServer::handleSocketErrors);
    }
    if (m_sslServer->isListening()) return true;
    if (const auto exception = configure(); !exception.isEmpty()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "open failed: " + exception);
        emit refreshPort(m_portConfig["portName"].toString(), false);
        return false;
    }

    if (m_sslServer->listen(QHostAddress(m_portConfig["localHost"].toString()), m_portConfig["localPort"].toInt())) {
        emit refreshPort(m_portConfig["portName"].toString(), true);
        emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()),
                       QString("started on %1:%2").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt())));
        return true;
    }
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_sslServer->errorString()));
    emit refreshPort(m_portConfig["portName"].toString(), false);
    return false;
}

void SslServer::close() {
    if (m_sslServer == nullptr) return;

    m_sslServer->close();
    for (const auto &buffer: m_bufferHash) buffer->close();
    const auto peers = m_peerHash.values();
    for (auto *peer: peers) {
        if (peer == nullptr) continue;
        peer->disconnectFromHost();
        if (peer->state() != QAbstractSocket::UnconnectedState) peer->waitForDisconnected(1000);
        peer->deleteLater();
    }
    m_peerHash.clear();
    m_bufferHash.clear();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void SslServer::clear() {
    for (const auto &buffer: m_bufferHash) buffer->clear();
}

bool SslServer::write(const QByteArray &txData, const QString &logFormat) {
    return write(txData, "", logFormat);
}

bool SslServer::write(const QByteArray &txData, const QString &peerIp, const QString &logFormat) {
    if (m_sslServer == nullptr || !m_sslServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    if (peerIp.isEmpty()) {
        for (auto *peer: m_peerHash) {
            peer->write(txData);
            handleLog(LogType::Transmit, txData, peer->property("peerIp").toString(), logFormat);
        }
    } else {
        const auto peer = m_peerHash.constFind(peerIp);
        if (peer == m_peerHash.constEnd()) {
            emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
            return false;
        }
        peer.value()->write(txData);
        handleLog(LogType::Transmit, txData, peerIp, logFormat);
    }
    return true;
}

// protected
std::shared_ptr<RingBuffer> SslServer::bufferGet(const QStringList &source) {
    if (source.isEmpty() && m_peerHash.isEmpty()) return {};
    if (!m_sslServer || !m_sslServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const auto peerIp = source.isEmpty() ? m_peerHash.constBegin().key() : source.first();
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer) emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
    return buffer;
}

// private
QString SslServer::configure() {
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
    m_sslServer->setSslConfiguration(configuration);
    return {};
}

void SslServer::handleStateChanged(QSslSocket *sslServerPeer, const QAbstractSocket::SocketState state) {
    const QString peerIp = sslServerPeer->property("peerIp").toString();
    QString message{};
    switch (state) {
        case QAbstractSocket::UnconnectedState: {
            const auto peer = m_peerHash.constFind(peerIp);
            if (peer == m_peerHash.constEnd() || peer.value() != sslServerPeer) {
                sslServerPeer->deleteLater();
                return;
            }
            m_peerHash.remove(peerIp);
            m_bufferHash.take(peerIp)->close();
            sslServerPeer->deleteLater();
            message = QString("lost connection from %1").arg(peerIp);
        }
        break;
        case QAbstractSocket::ConnectedState:
            if (const auto previous = m_bufferHash.value(peerIp)) previous->close();
            m_peerHash.insert(peerIp, sslServerPeer);
            m_bufferHash.insert(peerIp, std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest));
            message = QString("accepts encrypted connection from %1").arg(peerIp);
            break;
        case QAbstractSocket::ClosingState:
            message = QString("disconnecting from %1").arg(peerIp);
            break;
        default: return;
    }
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), message);
}

void SslServer::handleNewConnection() {
    while (m_sslServer->hasPendingConnections()) {
        auto *peer = qobject_cast<QSslSocket *>(m_sslServer->nextPendingConnection());
        if (peer == nullptr) continue;
        const QString peerIp = peer->peerAddress().toString() + ":" + QString::number(peer->peerPort());
        peer->setProperty("peerIp", peerIp);
        connect(peer, &QSslSocket::readyRead, this, [this, peer] { handleReadyRead(peer); });
        connect(peer, &QSslSocket::stateChanged, this, [this, peer](QAbstractSocket::SocketState state) { handleStateChanged(peer, state); });
        connect(peer, &QSslSocket::errorOccurred, this, [this, peer](QAbstractSocket::SocketError error) { handleSocketError(peer, error); });
        handleStateChanged(peer, peer->state());
    }
}

void SslServer::handleReadyRead(QSslSocket *sslServerPeer) {
    const QString peerIp = sslServerPeer->property("peerIp").toString();
    const auto rxData = sslServerPeer->readAll();
    if (rxData.isEmpty()) return;
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer || m_peerHash.value(peerIp) != sslServerPeer) return;
    if (buffer->write(rxData) != rxData.size()) {
        if (buffer->isClosed()) return;
        emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), "buffer overflow");
        if (m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::Close) sslServerPeer->disconnectFromHost();
        return;
    }
    handleLog(LogType::Receive, rxData, peerIp);
    emit readyRead({peerIp});
}

void SslServer::handleServerError(const QAbstractSocket::SocketError error) {
    if (error == QAbstractSocket::SocketTimeoutError) return;
    if (m_sslServer->isListening()) m_sslServer->close();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), m_sslServer->errorString());
}

void SslServer::handleSocketError(const QSslSocket *sslServerPeer, const QAbstractSocket::SocketError error) {
    if (sslServerPeer == nullptr || error == QAbstractSocket::SocketTimeoutError) return;
    if (error == QAbstractSocket::SslHandshakeFailedError && !sslServerPeer->sslHandshakeErrors().isEmpty()) return;
    const auto cachedPeerIp = sslServerPeer->property("peerIp").toString();
    const QString peerIp = cachedPeerIp.isEmpty() ? sslServerPeer->peerAddress().toString() + ":" + QString::number(sslServerPeer->peerPort()) : cachedPeerIp;
    emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), QString("error: %1").arg(sslServerPeer->errorString()));
}

void SslServer::handleSocketErrors(const QSslSocket *sslServerPeer, const QList<QSslError> &errors) {
    const QString peerIp = sslServerPeer->peerAddress().toString() + ":" + QString::number(sslServerPeer->peerPort());
    for (const auto &error: errors) emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), error.errorString());
}

void SslServer::handleLog(const LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat) {
    const auto prefix = QString("[%1:%2 %3 %4]").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt()),
                                                     type == LogType::Transmit ? "-&gt;" : "&lt;-", peerIp);
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
