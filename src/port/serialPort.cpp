#include "port/serialPort.h"

#include <QSerialPort>
#include <QSerialPortInfo>

// public
QVariantList SerialPort::enumerate() {
    QVariantList devices{};
    for (const auto &port: QSerialPortInfo::availablePorts()) {
        devices.append(QVariantHash{{"deviceName", port.portName()}, {"name", port.description()}});
    }
    return devices;
}

SerialPort::SerialPort(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig) {
}

SerialPort::~SerialPort() {
    close();
}

PortType::Value SerialPort::type() {
    return PortType::SerialPort;
}

QJsonObject SerialPort::config() {
    return m_portConfig;
}

QVariantHash SerialPort::info() {
    QString parity{};
    switch (m_portConfig["parity"].toInt()) {
        case 0: parity = "no";
            break;
        case 2: parity = "even";
            break;
        case 3: parity = "odd";
            break;
        case 4: parity = "space";
            break;
        case 5: parity = "mark";
            break;
        default: parity = "?";
    }
    const int stopBits = m_portConfig["stopBits"].toInt();
    return {
        {"status", m_serialPort && m_serialPort->isOpen() ? "opened" : "closed"},
        {"portName", m_portConfig["portName"].toString()},
        {"deviceName", m_portConfig["deviceName"].toString()},
        {"baudRate", m_portConfig["baudRate"].toInt()},
        {"dataBits", m_portConfig["dataBits"].toInt()},
        {"parity", parity},
        {"stopBits", stopBits == QSerialPort::OneAndHalfStop ? 1.5 : stopBits},
        {"bufferSize", m_portConfig["bufferSize"].toInt()},
        {"bufferUsed", m_buffer ? m_buffer->used() : 0},
        {"overflowPolicy", m_portConfig["overflowPolicy"].toInt()}
    };
}

bool SerialPort::open() {
    // status check
    if (m_serialPort == nullptr) {
        m_serialPort = new QSerialPort(this);
        connect(m_serialPort, &QSerialPort::readyRead, this, &SerialPort::handleReadyRead);
        connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialPort::handleError);
    }
    if (m_serialPort->isOpen()) return true;
    // port open
    m_buffer = std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest);
    m_serialPort->setPortName(m_portConfig["deviceName"].toString());
    m_serialPort->setBaudRate(m_portConfig["baudRate"].toInt());
    m_serialPort->setDataBits(static_cast<QSerialPort::DataBits>(m_portConfig["dataBits"].toInt()));
    m_serialPort->setParity(static_cast<QSerialPort::Parity>(m_portConfig["parity"].toInt()));
    m_serialPort->setStopBits(static_cast<QSerialPort::StopBits>(m_portConfig["stopBits"].toInt()));
    if (m_serialPort->open(QSerialPort::ReadWrite)) {
        emit refreshPort(m_portConfig["portName"].toString(), true);
        emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "opened");
        return true;
    }
    m_buffer->close();
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_serialPort->errorString()));
    return false;
}

void SerialPort::close() {
    if (m_buffer) m_buffer->close();
    // status check
    if (m_serialPort == nullptr) return;
    // port close
    m_serialPort->close();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void SerialPort::clear() {
    if (m_buffer) m_buffer->clear();
}

bool SerialPort::write(const QByteArray &txData, const QString &logFormat) {
    // check port status
    if (m_serialPort == nullptr || !m_serialPort->isOpen()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    if (m_serialPort->write(txData) < 0) return false;
    handleLog(LogType::Transmit, txData, logFormat);
    return true;
}

// protected
std::shared_ptr<RingBuffer> SerialPort::bufferGet(const QStringList &) {
    return m_buffer;
}

// private
void SerialPort::handleReadyRead() {
    const auto rxData = m_serialPort->readAll();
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

void SerialPort::handleError() {
    if (m_serialPort->error() == QSerialPort::NoError || m_serialPort->error() == QSerialPort::TimeoutError) return;
    if (m_buffer) m_buffer->close();
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
    }
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("%1").arg(m_serialPort->errorString()));
}

void SerialPort::handleLog(const LogType::Value type, const QByteArray &data, const QString &logFormat) {
    const auto prefix = QString("[%1] %2").arg(m_serialPort->portName(), type == LogType::Transmit ? "-&gt;" : "&lt;-");
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
