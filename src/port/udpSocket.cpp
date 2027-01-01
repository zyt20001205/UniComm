#include "port/udpSocket.h"

#include <QUdpSocket>

// public
UdpSocket::UdpSocket(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
}

UdpSocket::~UdpSocket() {
    close();
}

PortType::Value UdpSocket::type() {
    return PortType::UdpSocket;
}

QJsonObject UdpSocket::config() {
    return m_portConfig;
}

QVariantHash UdpSocket::info() {
    return {
        {"status", m_udpSocket && m_udpSocket->state() == QAbstractSocket::ConnectedState ? "connected" : "disconnected"},
        {"localHost", m_portConfig["localHost"].toString()},
        {"localPort", m_udpSocket ? m_udpSocket->localPort() : 0},
        {"remoteHost", m_portConfig["remoteHost"].toString()},
        {"remotePort", m_portConfig["remotePort"].toInt()},
        {"bufferSize", m_portConfig["bufferSize"].toInt()},
        {"bufferUsed", m_buffer ? m_buffer->used() : 0},
        {"overflowPolicy", m_portConfig["overflowPolicy"].toInt()}
    };
}

bool UdpSocket::open() {
    if (m_udpSocket == nullptr) {
        m_udpSocket = new QUdpSocket(this);
        connect(m_udpSocket, &QUdpSocket::stateChanged, this, &UdpSocket::handleStateChanged);
        connect(m_udpSocket, &QUdpSocket::readyRead, this, &UdpSocket::handleReadyRead);
        connect(m_udpSocket, &QUdpSocket::errorOccurred, this, &UdpSocket::handleError);
    }
    if (m_udpSocket->state() == QAbstractSocket::ConnectedState) return true;
    if (m_udpSocket->state() == QAbstractSocket::ClosingState) m_udpSocket->abort();
    if (m_udpSocket->state() == QAbstractSocket::UnconnectedState) {
        m_buffer = std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest);
        if (!m_udpSocket->bind(QHostAddress(m_portConfig["localHost"].toString()), m_portConfig["localPort"].toInt())) {
            m_buffer->close();
            emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_udpSocket->errorString()));
            return false;
        }
    }
    if (m_udpSocket->state() == QAbstractSocket::BoundState) {
        m_udpSocket->connectToHost(m_portConfig["remoteHost"].toString(), m_portConfig["remotePort"].toInt());
    }
    if (!m_udpSocket->waitForConnected()) {
        m_buffer->close();
        m_udpSocket->abort();
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "open failed");
        return false;
    }
    return true;
}

void UdpSocket::close() {
    if (m_buffer) m_buffer->close();
    if (m_udpSocket == nullptr) return;
    if (m_udpSocket->isOpen()) {
        m_udpSocket->close();
    }
}

void UdpSocket::clear() {
    if (m_buffer) m_buffer->clear();
}

bool UdpSocket::write(const QByteArray &txData, const QString &logFormat) {
    // check port status
    if (m_udpSocket == nullptr || m_udpSocket->state() != QAbstractSocket::ConnectedState) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    m_udpSocket->write(txData);
    handleLog(LogType::Transmit, txData, logFormat);
    return true;
}

// protected
std::shared_ptr<RingBuffer> UdpSocket::bufferGet(const QStringList &) {
    return m_buffer;
}

// private
void UdpSocket::handleStateChanged(const QAbstractSocket::SocketState state) {
    const auto remote = QString("%1:%2").arg(m_portConfig["remoteHost"].toString(), QString::number(m_portConfig["remotePort"].toInt()));
    QString message{};
    switch (state) {
        case QAbstractSocket::UnconnectedState:
            if (m_buffer) m_buffer->close();
            message = QString("unconnected: %1").arg(remote);
            break;
        case QAbstractSocket::HostLookupState:
            message = QString("looking up host for %1").arg(remote);
            break;
        case QAbstractSocket::ConnectingState:
            message = QString("connecting to %1").arg(remote);
            break;
        case QAbstractSocket::ConnectedState:
            message = QString("connected to %1").arg(remote);
            break;
        case QAbstractSocket::BoundState:
            message = QString("bound to %1:%2").arg(m_udpSocket->localAddress().toString(), QString::number(m_udpSocket->localPort()));
            break;
        case QAbstractSocket::ClosingState:
            message = QString("disconnecting from %1").arg(remote);
            break;
        default: break;
    }
    emit refreshPort(m_portConfig["portName"].toString(), state == QAbstractSocket::ConnectedState);
    if (!message.isEmpty()) emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), message);
}

void UdpSocket::handleReadyRead() {
    const auto rxData = m_udpSocket->readAll();
    if (rxData.isEmpty()) return;
    if (m_buffer->write(rxData) != rxData.size()) {
        if (m_buffer->isClosed()) return;
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "buffer overflow");
        if (m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::Close) close();
        return;
    }
    handleLog(LogType::Receive, rxData);
    emit readyRead();
}

void UdpSocket::handleError() {
    if (m_udpSocket->error() == QAbstractSocket::SocketTimeoutError) return;
    if (m_udpSocket->isOpen()) {
        m_udpSocket->close();
    }
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("%1").arg(m_udpSocket->errorString()));
}

void UdpSocket::handleLog(const LogType::Value type, const QByteArray &data, const QString &logFormat) {
    const auto prefix = QString("[%1:%2 %3 %4:%5]").arg(
        m_portConfig["localHost"].toString(), QString::number(m_udpSocket->localPort()), type == LogType::Transmit ? "-&gt;" : "&lt;-",
        m_portConfig["remoteHost"].toString(), QString::number(m_portConfig["remotePort"].toInt()));
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
