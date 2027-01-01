#include "port/tcpServer.h"

#include <QTcpServer>
#include <QTcpSocket>

#include "port/module/ringBuffer.h"

TcpServer::TcpServer(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
}

TcpServer::~TcpServer() {
    close();
}

PortType::Value TcpServer::type() {
    return PortType::TcpServer;
}

QJsonObject TcpServer::config() {
    return m_portConfig;
}

QVariantHash TcpServer::info() {
    QVariantHash infoHash = {
        {"status", m_tcpServer && m_tcpServer->isListening() ? "opened" : "closed"},
        {"localHost", m_portConfig["localHost"].toString()},
        {"localPort", m_portConfig["localPort"].toInt()},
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
                            {"used", buffer->used()},
                            {"capacity", m_portConfig["bufferSize"].toInt()}
                        });
    }
    return infoHash;
}

bool TcpServer::open() {
    // status check
    if (m_tcpServer == nullptr) {
        m_tcpServer = new QTcpServer(this);
        connect(m_tcpServer, &QTcpServer::newConnection, this, &TcpServer::handleNewConnection);
        connect(m_tcpServer, &QTcpServer::acceptError, this, &TcpServer::handleServerError);
    }
    if (m_tcpServer->isListening()) return true;
    // open port
    // m_tcpServer->setMaxPendingConnections();
    if (m_tcpServer->listen(QHostAddress(m_portConfig["localHost"].toString()), m_portConfig["localPort"].toInt())) {
        emit refreshPort(m_portConfig["portName"].toString(), true);
        emit appendLog(LogType::Info,
                       QString("[%1]").arg(m_portConfig["portName"].toString()),
                       QString("started on %1:%2").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt())));
        return true;
    }
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_tcpServer->errorString()));
    emit refreshPort(m_portConfig["portName"].toString(), false);
    return false;
}

void TcpServer::close() {
    // status check
    if (m_tcpServer == nullptr) return;
    // port close
    m_tcpServer->close();
    for (const auto &buffer: m_bufferHash) buffer->close();
    const auto peers = m_peerHash.values();
    for (QTcpSocket *tcpServerPeer: peers) {
        if (tcpServerPeer) {
            tcpServerPeer->disconnectFromHost();
            if (tcpServerPeer->state() != QAbstractSocket::UnconnectedState) {
                tcpServerPeer->waitForDisconnected(1000);
            }
            tcpServerPeer->deleteLater();
        }
    }
    m_peerHash.clear();
    m_bufferHash.clear();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void TcpServer::clear() {
    for (const auto &buffer: m_bufferHash) buffer->clear();
}

bool TcpServer::write(const QByteArray &txData, const QString &logFormat) {
    return write(txData, "", logFormat);
}

bool TcpServer::write(const QByteArray &txData, const QString &peerIp, const QString &logFormat) {
    // check port status
    if (m_tcpServer == nullptr || !m_tcpServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    if (peerIp.isEmpty()) {
        for (QTcpSocket *tcpServerPeer: m_peerHash) {
            tcpServerPeer->write(txData);
            handleLog(LogType::Transmit, txData, tcpServerPeer->property("peerIp").toString(), logFormat);
        }
    } else {
        const auto peer = m_peerHash.constFind(peerIp);
        if (peer == m_peerHash.constEnd()) {
            emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
            return false;
        }
        QTcpSocket *tcpServerPeer = peer.value();
        tcpServerPeer->write(txData);
        handleLog(LogType::Transmit, txData, peerIp, logFormat);
    }
    return true;
}

// protected
std::shared_ptr<RingBuffer> TcpServer::bufferGet(const QStringList &source) {
    if (source.isEmpty() && m_peerHash.isEmpty()) return {};
    if (!m_tcpServer || !m_tcpServer->isListening()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return {};
    }
    const auto peerIp = source.isEmpty() ? m_peerHash.constBegin().key() : source.first();
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer) emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "peer not found");
    return buffer;
}

// private
void TcpServer::handleStateChanged(QTcpSocket *tcpServerPeer, const QAbstractSocket::SocketState state) {
    const QString peerIp = tcpServerPeer->property("peerIp").toString();
    QString message{};
    switch (state) {
        case QAbstractSocket::UnconnectedState: {
            const auto peer = m_peerHash.constFind(peerIp);
            if (peer == m_peerHash.constEnd() || peer.value() != tcpServerPeer) {
                tcpServerPeer->deleteLater();
                return;
            }
            m_peerHash.remove(peerIp);
            m_bufferHash.take(peerIp)->close();
            tcpServerPeer->deleteLater();
            message = QString("lost connection from %1").arg(peerIp);
        }
        break;
        case QAbstractSocket::ConnectedState:
            if (const auto previous = m_bufferHash.value(peerIp)) previous->close();
            m_peerHash.insert(peerIp, tcpServerPeer);
            m_bufferHash.insert(peerIp, std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest));
            message = QString("accepts connection from %1").arg(peerIp);
            break;
        case QAbstractSocket::ClosingState:
            message = QString("disconnecting from %1").arg(peerIp);
            break;
        default: return;
    }
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), message);
}

void TcpServer::handleNewConnection() {
    while (m_tcpServer->hasPendingConnections()) {
        QTcpSocket *tcpServerPeer = m_tcpServer->nextPendingConnection();
        if (tcpServerPeer == nullptr) continue;
        const QString peerIp = tcpServerPeer->peerAddress().toString() + ":" + QString::number(tcpServerPeer->peerPort());
        tcpServerPeer->setProperty("peerIp", peerIp);
        connect(tcpServerPeer, &QTcpSocket::readyRead, this, [this, tcpServerPeer] { handleReadyRead(tcpServerPeer); });
        connect(tcpServerPeer, &QTcpSocket::stateChanged, this, [this, tcpServerPeer](QAbstractSocket::SocketState state) { handleStateChanged(tcpServerPeer, state); });
        connect(tcpServerPeer, &QTcpSocket::errorOccurred, this, [this, tcpServerPeer](QAbstractSocket::SocketError error) { handleSocketError(tcpServerPeer, error); });
        handleStateChanged(tcpServerPeer, tcpServerPeer->state());
    }
}

void TcpServer::handleReadyRead(QTcpSocket *tcpServerPeer) {
    const QString peerIp = tcpServerPeer->property("peerIp").toString();
    const auto rxData = tcpServerPeer->readAll();
    if (rxData.isEmpty()) return;
    const auto buffer = m_bufferHash.value(peerIp);
    if (!buffer || m_peerHash.value(peerIp) != tcpServerPeer) return;
    if (buffer->write(rxData) != rxData.size()) {
        if (buffer->isClosed()) return;
        emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), "buffer overflow");
        if (m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::Close) tcpServerPeer->disconnectFromHost();
        return;
    }
    handleLog(LogType::Receive, rxData, peerIp);
    emit readyRead({peerIp});
}

void TcpServer::handleServerError(const QAbstractSocket::SocketError error) {
    if (error == QAbstractSocket::SocketTimeoutError) return;
    if (m_tcpServer->isListening()) {
        m_tcpServer->close();
    }
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("%1").arg(m_tcpServer->errorString()));
}

void TcpServer::handleSocketError(const QTcpSocket *tcpServerPeer, const QAbstractSocket::SocketError error) {
    if (error == QAbstractSocket::SocketTimeoutError) return;
    const QString peerIp = tcpServerPeer->property("peerIp").toString();
    emit appendLog(LogType::Error, QString("[%1]").arg(peerIp), QString("error: %1").arg(tcpServerPeer->errorString()));
}

void TcpServer::handleLog(const LogType::Value type, const QByteArray &data, const QString &peerIp, const QString &logFormat) {
    const auto prefix = QString("[%1:%2 %3 %4]").arg(m_portConfig["localHost"].toString(), QString::number(m_portConfig["localPort"].toInt()),
                                                     type == LogType::Transmit ? "-&gt;" : "&lt;-", peerIp);
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
