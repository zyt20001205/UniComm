#include "port/serialPort.h"

#include <QDeadlineTimer>
#include <QScopedValueRollback>
#include <QSerialPort>
#include <QSerialPortInfo>

#include "util/uniCast.h"

// public
QVariantList SerialPort::enumerate() {
    QVariantList devices{};
    for (const auto &port: QSerialPortInfo::availablePorts()) {
        const auto deviceName = port.portName();
        const auto name = port.description();
        devices.append(QVariantHash{
            {"deviceName", deviceName},
            {"name", name},
            {"display", name.isEmpty() ? deviceName : QString("%1 \u00b7 %2").arg(deviceName, name)}
        });
    }
    return devices;
}

SerialPort::SerialPort(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig),
      m_buffer(portConfig["bufferSize"].toInt()) {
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
    QString stopBits{};
    switch (m_portConfig["stopBits"].toInt()) {
        case 1: stopBits = "1";
            break;
        case 3: stopBits = "1.5";
            break;
        case 2: stopBits = "2";
            break;
        default: stopBits = "?";
    }
    return {
        {"status", m_serialPort && m_serialPort->isOpen() ? "opened" : "closed"},
        {"portName", m_portConfig["portName"].toString()},
        {"deviceName", m_portConfig["deviceName"].toString()},
        {"baudRate", QString::number(m_portConfig["baudRate"].toInt())},
        {"dataBits", QString::number(m_portConfig["dataBits"].toInt())},
        {"parity", parity},
        {"stopBits", stopBits},
        {"bufferSize", QString::number(m_portConfig["bufferSize"].toInt())},
        {"bufferUsed", QString::number(m_buffer.used())}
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
    m_buffer.clear();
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
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("open failed: %1").arg(m_serialPort->errorString()));
    return false;
}

void SerialPort::close() {
    // status check
    if (m_serialPort == nullptr) return;
    // port close
    m_serialPort->close();
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Info, QString("[%1]").arg(m_portConfig["portName"].toString()), "closed");
}

void SerialPort::clear() {
    m_buffer.clear();
}

bool SerialPort::write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) {
    QScopedValueRollback configRollback(m_portConfig);
    if (!logFormat.isEmpty()) m_portConfig["logFormat"] = logFormat;
    if (!txSuffix.isEmpty()) m_portConfig["txSuffix"] = txSuffix;
    QByteArray f_txData = txData;
    if (m_portConfig["txSuffix"].toString() == "crlf") f_txData += "\r\n";
    else if (m_portConfig["txSuffix"].toString() == "modbus crc") f_txData += uni_cast<ModbusCRC>(f_txData).value;
    else if (m_portConfig["txSuffix"].toString() == "modbus lrc") f_txData += uni_cast<ModbusLRC>(f_txData).value;
    // call handle write
    return handleWrite(f_txData);
}

QByteArray SerialPort::read(const int length, const int timeout, const QString &logFormat, const bool peek) {
    QScopedValueRollback configRollback(m_portConfig);
    if (!logFormat.isEmpty()) m_portConfig["logFormat"] = logFormat;
    return handleRead(length, timeout, peek);
}

QByteArray SerialPort::readUntil(const QByteArray &text, const int timeout, const QString &logFormat, const bool peek) {
    QScopedValueRollback configRollback(m_portConfig);
    if (!logFormat.isEmpty()) m_portConfig["logFormat"] = logFormat;
    return handleReadUntil(text, timeout, peek);
}

// private
void SerialPort::handleReadyRead() {
    const auto rxData = m_serialPort->readAll();
    if (m_buffer.write(rxData) != rxData.size()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "buffer overflow");
        close();
    }
    handleLog(LogType::Receive, rxData);
}

void SerialPort::handleError() {
    if (m_serialPort->error() == QSerialPort::NoError || m_serialPort->error() == QSerialPort::TimeoutError) return;
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
    }
    emit refreshPort(m_portConfig["portName"].toString(), false);
    emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString("%1").arg(m_serialPort->errorString()));
}

bool SerialPort::handleWrite(const QByteArray &f_txData) {
    // check port status
    if (m_serialPort == nullptr || !m_serialPort->isOpen()) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "not opened");
        return false;
    }
    if (m_serialPort->write(f_txData) < 0) return false;
    handleLog(LogType::Transmit, f_txData);
    return true;
}

QByteArray SerialPort::handleRead(const int length, const int timeout, const bool peek) {
    const int minimum = length == 0 ? 1 : length;
    const QDeadlineTimer deadline(timeout);
    while (m_buffer.used() < minimum) {
        if (m_serialPort == nullptr || !m_serialPort->isOpen() || deadline.hasExpired()) break;
        m_serialPort->waitForReadyRead(10);
    }
    return m_buffer.read(length, peek);
}

QByteArray SerialPort::handleReadUntil(const QByteArray &text, const int timeout, const bool peek) {
    if (text.isEmpty()) return {};
    const QDeadlineTimer deadline(timeout);
    QByteArray data = m_buffer.readUntil(text, peek);
    while (data.isEmpty()) {
        if (m_serialPort == nullptr || !m_serialPort->isOpen() || deadline.hasExpired()) break;
        m_serialPort->waitForReadyRead(10);
        data = m_buffer.readUntil(text, peek);
    }
    return data;
}

void SerialPort::handleLog(const LogType::Value type, const QByteArray &data) {
    QString message{};
    const QString logFormat = m_portConfig["logFormat"].toString();
    if (logFormat == "raw") {
        message.reserve(data.size() * 4);
        for (const char c: data) message += QString("\\x%1").arg(static_cast<quint8>(c), 2, 16, QChar('0'));
    } else if (logFormat == "hex") message = data.toHex(' ').toUpper();
    else if (logFormat == "ascii") message = QString::fromLatin1(data);
    else message = QString::fromUtf8(data);

    if (type == LogType::Transmit) {
        emit appendLog(type, QString("[%1] -&gt;").arg(m_serialPort->portName()), message);
    } else {
        emit appendLog(type, QString("[%1] &lt;-").arg(m_serialPort->portName()), message);
    }
}
