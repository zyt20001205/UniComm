#include "port/webSocketClient.h"

#include <QFile>
#include <QSslCipher>
#include <QSslConfiguration>
#include <QSslKey>
#include <QSslSocket>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

// public
WebSocketClient::WebSocketClient(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
    m_url = QUrl((portConfig["secure"].toBool() ? "wss://" : "ws://") + portConfig["remoteHost"].toString());
    m_url.setPort(portConfig["remotePort"].toInt());
}

WebSocketClient::~WebSocketClient() {
    close();
}

PortType::Value WebSocketClient::type() {
    return PortType::WebSocketClient;
}

QJsonObject WebSocketClient::config() {
    return m_portConfig;
}

QVariantHash WebSocketClient::info() {
    QString status{};
    if (m_webSocketClient == nullptr) {
        status = "unconnected";
    } else {
        switch (m_webSocketClient->state()) {
            case QAbstractSocket::UnconnectedState: status = "unconnected";
                break;
            case QAbstractSocket::HostLookupState: status = "looking up host";
                break;
            case QAbstractSocket::ConnectingState: status = "connecting";
                break;
            case QAbstractSocket::ConnectedState: status = "connected";
                break;
            case QAbstractSocket::ClosingState: status = "closing";
                break;
            case QAbstractSocket::BoundState: status = "bound to local address";
                break;
            default: status = "unknown";
        }
    }
    return {
        {"status", status},
        {"localHost", m_localHost},
        {"localPort", m_localPort},
        {"remoteHost", m_url.host()},
        {"remotePort", m_url.port()},
        {"secure", m_portConfig["secure"].toBool()},
        {"caCertificate", m_portConfig["caCertificate"].toString()},
        {"certificate", m_portConfig["certificate"].toString()},
        {"privateKey", m_portConfig["privateKey"].toString()},
        {"hasPrivateKeyPassword", !m_portConfig["privateKeyPassword"].toString().isEmpty()},
        {
            "protocol",
            m_webSocketClient && m_portConfig["secure"].toBool() && m_webSocketClient->state() == QAbstractSocket::ConnectedState
                ? m_webSocketClient->sslConfiguration().sessionCipher().protocolString()
                : QString{}
        },
        {
            "cipher",
            m_webSocketClient && m_portConfig["secure"].toBool() && m_webSocketClient->state() == QAbstractSocket::ConnectedState
                ? m_webSocketClient->sslConfiguration().sessionCipher().name()
                : QString{}
        },
        {"closeCode", m_webSocketClient ? static_cast<int>(m_webSocketClient->closeCode()) : 0},
        {"closeReason", m_webSocketClient ? m_webSocketClient->closeReason() : QString()},
        {"bufferSize", m_portConfig["bufferSize"].toInt()},
        {"bufferUsed", m_buffer ? m_buffer->used() : 0},
        {"overflowPolicy", m_portConfig["overflowPolicy"].toInt()}
    };
}

bool WebSocketClient::open() {
    if (m_webSocketClient == nullptr) {
        m_webSocketClient = new UWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);
        connect(m_webSocketClient, &QWebSocket::stateChanged, this, &WebSocketClient::handleStateChanged);
        connect(m_webSocketClient, &QWebSocket::binaryMessageReceived, this, &WebSocketClient::handleReadyRead);
        connect(m_webSocketClient, &QWebSocket::textMessageReceived, this, [this](const QString &message) { handleReadyRead(message.toUtf8()); });
        connect(m_webSocketClient, &QWebSocket::errorOccurred, this, &WebSocketClient::handleError);
        connect(m_webSocketClient, &QWebSocket::sslErrors, this, &WebSocketClient::handleErrors);
    }
    if (m_webSocketClient->state() == QAbstractSocket::ConnectedState) return true;
    if (m_webSocketClient->state() == QAbstractSocket::ClosingState) m_webSocketClient->abort();
    if (m_webSocketClient->state() == QAbstractSocket::UnconnectedState) {
        m_sslErrorsHandled = false;
        if (const auto exception = configure(); !exception.isEmpty()) {
            emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "open failed: " + exception);
            emit refreshPort(m_portConfig["portName"].toString(), false);
            return false;
        }
        m_buffer = std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest);
        m_webSocketClient->open(m_url);
    }
    if (!m_webSocketClient->waitForConnected()) {
        m_buffer->close();
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "open failed");
        return false;
    }

    return true;
}

void WebSocketClient::close() {
    if (m_buffer) m_buffer->close();
    if (m_webSocketClient == nullptr) return;

    switch (m_webSocketClient->state()) {
        case QAbstractSocket::ConnectedState:
            m_webSocketClient->close();
            break;
        case QAbstractSocket::ConnectingState:
        case QAbstractSocket::HostLookupState:
            m_webSocketClient->abort();
            break;
        default:
            break;
    }
}

void WebSocketClient::clear() {
    if (m_buffer) m_buffer->clear();
}

bool WebSocketClient::write(const QByteArray &txData, const QString &logFormat) {
    return write(txData, WebSocketMessageType::Binary, logFormat);
}

bool WebSocketClient::write(const QByteArray &txData, const WebSocketMessageType::Value messageType, const QString &logFormat) {
    if (messageType != WebSocketMessageType::Text && messageType != WebSocketMessageType::Binary) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "invalid message type");
        return false;
    }
    if (messageType == WebSocketMessageType::Text && !txData.isValidUtf8()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "invalid UTF-8 text");
        return false;
    }
    if (m_webSocketClient == nullptr || m_webSocketClient->state() != QAbstractSocket::ConnectedState) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    const auto written = messageType == WebSocketMessageType::Text
                             ? m_webSocketClient->sendTextMessage(QString::fromUtf8(txData))
                             : m_webSocketClient->sendBinaryMessage(txData);
    if (written != txData.size()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "write failed");
        return false;
    }
    handleLog(LogType::Transmit, txData, logFormat);
    return true;
}

// protected
std::shared_ptr<RingBuffer> WebSocketClient::bufferGet(const QStringList &) {
    return m_buffer;
}

// private
QString WebSocketClient::configure() {
    if (!m_portConfig["secure"].toBool()) return {};

    auto configuration = QSslConfiguration::defaultConfiguration();
    configuration.setProtocol(QSsl::TlsV1_2OrLater);
    configuration.setLocalCertificateChain({});
    configuration.setPrivateKey({});
    configuration.setPeerVerifyMode(QSslSocket::VerifyPeer);

    const auto caCertificate = m_portConfig["caCertificate"].toString();
    if (!caCertificate.isEmpty()) {
        QFile file(QUrl(caCertificate).toLocalFile());
        if (!file.open(QIODevice::ReadOnly)) return "cannot open CA certificate: " + file.errorString();
        const auto certificates = QSslCertificate::fromDevice(&file, QSsl::Pem);
        if (certificates.isEmpty()) return "CA certificate invalid";
        configuration.addCaCertificates(certificates);
    }

    const auto certificate = m_portConfig["certificate"].toString();
    const auto privateKey = m_portConfig["privateKey"].toString();
    const auto password = m_portConfig["privateKeyPassword"].toString().toUtf8();
    if (certificate.isEmpty() != privateKey.isEmpty()) return "client certificate and private key must be provided together";
    if (certificate.isEmpty() && !password.isEmpty()) return "private key password requires a client certificate and private key";
    if (!certificate.isEmpty()) {
        QFile certificateFile(QUrl(certificate).toLocalFile());
        if (!certificateFile.open(QIODevice::ReadOnly)) return "cannot open client certificate: " + certificateFile.errorString();
        const auto certificates = QSslCertificate::fromDevice(&certificateFile, QSsl::Pem);
        if (certificates.isEmpty()) return "client certificate invalid";

        QFile privateKeyFile(QUrl(privateKey).toLocalFile());
        if (!privateKeyFile.open(QIODevice::ReadOnly)) return "cannot open private key: " + privateKeyFile.errorString();
        const QSslKey key(&privateKeyFile, certificates.first().publicKey().algorithm(), QSsl::Pem, QSsl::PrivateKey, password);
        if (key.isNull()) return "private key invalid or password incorrect";
        configuration.setLocalCertificateChain(certificates);
        configuration.setPrivateKey(key);
    }
    m_webSocketClient->setSslConfiguration(configuration);
    return {};
}

void WebSocketClient::handleStateChanged(const QAbstractSocket::SocketState state) {
    const auto url = m_url.toString();
    QString message{};
    switch (state) {
        case QAbstractSocket::UnconnectedState: {
            if (m_buffer) m_buffer->close();
            message = QString("unconnected: %1 (close code %2)").arg(url).arg(static_cast<int>(m_webSocketClient->closeCode()));
            const auto reason = m_webSocketClient->closeReason();
            if (!reason.isEmpty()) message += ": " + reason;
        }
        break;
        case QAbstractSocket::HostLookupState:
            message = QString("looking up host for %1").arg(url);
            break;
        case QAbstractSocket::ConnectingState:
            message = QString("connecting to %1").arg(url);
            break;
        case QAbstractSocket::ConnectedState:
            m_localHost = m_webSocketClient->localAddress().toString();
            m_localPort = m_webSocketClient->localPort();
            message = QString("connected to %1").arg(url);
            break;
        case QAbstractSocket::ClosingState:
            message = QString("disconnecting from %1").arg(url);
            break;
        default: break;
    }
    emit refreshPort(m_portConfig["portName"].toString(), state == QAbstractSocket::ConnectedState);
    if (!message.isEmpty()) emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), message);
}

void WebSocketClient::handleReadyRead(const QByteArray &rxData) {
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

void WebSocketClient::handleError() {
    if (m_webSocketClient->error() == QAbstractSocket::SocketTimeoutError) return;
    if (m_webSocketClient->error() == QAbstractSocket::SslHandshakeFailedError && m_sslErrorsHandled) return;
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), m_webSocketClient->errorString());
}

void WebSocketClient::handleErrors(const QList<QSslError> &errors) {
    m_sslErrorsHandled = !errors.isEmpty();
    for (const auto &error: errors) emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), error.errorString());
}

void WebSocketClient::handleLog(const LogType::Value type, const QByteArray &data, const QString &logFormat) {
    const auto prefix = QString("[%1:%2 %3 %4]").arg(m_localHost, QString::number(m_localPort), type == LogType::Transmit ? "-&gt;" : "&lt;-", m_url.toString());
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}

// public
bool UWebSocket::waitForConnected(const int msecs) {
    if (state() == QAbstractSocket::ConnectedState) return true;
    if (state() == QAbstractSocket::UnconnectedState) return false;

    QEventLoop loop{};
    QTimer timer{};
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, &loop, &QEventLoop::quit);
    connect(this, &QWebSocket::connected, &loop, &QEventLoop::quit);
    connect(this, &QWebSocket::errorOccurred, &loop, &QEventLoop::quit);
    connect(this, &QWebSocket::disconnected, &loop, &QEventLoop::quit);
    if (msecs >= 0) timer.start(msecs);
    loop.exec();
    if (state() == QAbstractSocket::ConnectedState) return true;
    abort();
    return false;
}
