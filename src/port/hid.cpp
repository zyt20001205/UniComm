#include "port/hid.h"

#include <QDeadlineTimer>
#include <QScopeGuard>
#include <QTimer>
#include <QUuid>
#include <optional>
#include <qt_windows.h>
#include <hidsdi.h>
#include <cfgmgr32.h>
#include <initguid.h>
#include <devpkey.h>

#include "util/uniCast.h"

// public
QVariantList Hid::enumerate() {
    QVariantList devices{};
    auto *list = hid_enumerate(0, 0);
    if (!list) {
        qWarning() << "HID discovery:" << QString::fromWCharArray(hid_error(nullptr));
        return devices;
    }
    const auto cleanup = qScopeGuard([list] { hid_free_enumeration(list); });
    for (const auto *device = list; device; device = device->next) devices.append(deviceInfo(*device));
    return devices;
}

Hid::Hid(const QJsonObject &portConfig, QObject *parent)
    : BasePort(parent),
      m_portConfig(portConfig),
      m_buffer(portConfig["bufferSize"].toInt()) {
}

Hid::~Hid() {
    close();
}

PortType::Value Hid::type() {
    return PortType::Hid;
}

QJsonObject Hid::config() {
    return m_portConfig;
}

QVariantHash Hid::info() {
    auto result = m_deviceInfo;
    result.insert("status", m_device ? "opened" : "closed");
    result.insert("portName", m_portConfig["portName"].toString());
    result.insert("path", m_portConfig["path"].toString());
    result.insert("bufferSize", QString::number(m_portConfig["bufferSize"].toInt()));
    result.insert("bufferUsed", QString::number(m_buffer.used()));
    return result;
}

bool Hid::open() {
    if (m_device) return true;
    m_buffer.clear();
    const auto portName = m_portConfig["portName"].toString();
    m_device = hid_open_path(m_portConfig["path"].toString().toUtf8().constData());
    if (!m_device) {
        const auto error = QString::fromWCharArray(hid_error(nullptr));
        emit refreshPort(portName, false);
        emit appendLog(LogType::Error, QString("[%1]").arg(portName), QString("open failed: %1").arg(error));
        return false;
    }
    if (const auto *device = hid_get_device_info(m_device)) m_deviceInfo = deviceInfo(*device);
    m_inputReport.resize(m_deviceInfo.value("inputReportByteLength").toInt());
    if (!m_timer) {
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, [this] {
            const QDeadlineTimer deadline(m_timer->interval());
            while (m_device && !deadline.hasExpired()) {
                if (!handleReadyRead(0, {})) break;
            }
        });
    }
    if (!m_inputReport.isEmpty()) m_timer->start(10);
    emit refreshPort(portName, true);
    emit appendLog(LogType::Info, QString("[%1]").arg(portName), "opened");
    return true;
}

void Hid::close() {
    if (!m_device) return;
    m_timer->stop();
    hid_close(m_device);
    m_device = nullptr;
    m_deviceInfo.clear();
    const auto portName = m_portConfig["portName"].toString();
    emit refreshPort(portName, false);
    emit appendLog(LogType::Info, QString("[%1]").arg(portName), "closed");
}

void Hid::clear() {
    m_buffer.clear();
}

bool Hid::write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) {
    const auto prefix = QString("[%1]").arg(m_portConfig["portName"].toString());
    if (!m_device) {
        emit appendLog(LogType::Error, prefix, "not opened");
        return false;
    }
    const auto suffix = txSuffix.isEmpty() ? m_portConfig["txSuffix"].toString() : txSuffix;
    QByteArray data = txData;
    if (suffix == "crlf") data += "\r\n";
    else if (suffix == "modbus crc") data += uni_cast<ModbusCRC>(data).value;
    else if (suffix == "modbus lrc") data += uni_cast<ModbusLRC>(data).value;

    const int maximum = m_deviceInfo.value("outputReportByteLength").toInt();
    if (data.isEmpty() || data.size() > maximum) {
        emit appendLog(LogType::Error, prefix, QString("invalid output report length: %1 (maximum %2)").arg(data.size()).arg(maximum));
        return false;
    }
    const int written = hid_write(m_device, reinterpret_cast<const unsigned char *>(data.constData()), data.size());
    if (written < data.size()) {
        emit appendLog(LogType::Error, prefix, written < 0 ? QString::fromWCharArray(hid_error(m_device)) : QStringLiteral("incomplete output report"));
        return false;
    }
    handleLog(LogType::Transmit, data, logFormat);
    return true;
}

QByteArray Hid::read(const int length, const int timeout, const QString &logFormat, const bool peek) {
    const int minimum = length == 0 ? 1 : length;
    const QDeadlineTimer deadline(timeout);
    while (m_buffer.used() < minimum && m_device && m_timer->isActive() && !deadline.hasExpired()) {
        handleReadyRead(deadline.isForever() ? 10 : qMin<qint64>(10, deadline.remainingTime()), logFormat);
    }
    return m_buffer.read(length, peek);
}

QByteArray Hid::readUntil(const QByteArray &text, const int timeout, const QString &logFormat, const bool peek) {
    if (text.isEmpty()) return {};
    const QDeadlineTimer deadline(timeout);
    auto data = m_buffer.readUntil(text, peek);
    while (data.isEmpty() && m_device && m_timer->isActive() && !deadline.hasExpired()) {
        handleReadyRead(deadline.isForever() ? 10 : qMin<qint64>(10, deadline.remainingTime()), logFormat);
        data = m_buffer.readUntil(text, peek);
    }
    return data;
}

// private
QVariant Hid::containerId(const QString &path) {
    wchar_t instanceId[MAX_DEVICE_ID_LEN]{};
    DEVPROPTYPE type{};
    ULONG size = sizeof(instanceId);
    if (CM_Get_Device_Interface_PropertyW(path.toStdWString().c_str(), &DEVPKEY_Device_InstanceId, &type,
                                          reinterpret_cast<PBYTE>(instanceId), &size, 0) != CR_SUCCESS
        || type != DEVPROP_TYPE_STRING) return {};

    DEVINST node{};
    if (CM_Locate_DevNodeW(&node, instanceId, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) return {};

    GUID id{};
    size = sizeof(id);
    if (CM_Get_DevNode_PropertyW(node, &DEVPKEY_Device_ContainerId, &type, reinterpret_cast<PBYTE>(&id), &size, 0) != CR_SUCCESS
        || type != DEVPROP_TYPE_GUID) return {};
    return QUuid(id).toString(QUuid::WithoutBraces);
}

static std::optional<HIDP_CAPS> capabilities(const QString &path) {
    const auto handle = CreateFileW(path.toStdWString().c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return std::nullopt;
    const auto close = qScopeGuard([handle] { CloseHandle(handle); });

    PHIDP_PREPARSED_DATA data{};
    if (!HidD_GetPreparsedData(handle, &data)) return std::nullopt;
    const auto cleanup = qScopeGuard([data] { HidD_FreePreparsedData(data); });

    HIDP_CAPS caps{};
    if (HidP_GetCaps(data, &caps) != HIDP_STATUS_SUCCESS) return std::nullopt;
    return caps;
}

QVariantHash Hid::deviceInfo(const hid_device_info &device) {
    const auto path = QString::fromUtf8(device.path);
    const auto caps = capabilities(path);
    return {
        {"path", path},
        {"containerId", containerId(path)},
        {"vendorId", device.vendor_id},
        {"productId", device.product_id},
        {"serialNumber", QString::fromWCharArray(device.serial_number)},
        {"manufacturer", QString::fromWCharArray(device.manufacturer_string)},
        {"product", QString::fromWCharArray(device.product_string)},
        {"releaseNumber", device.release_number},
        {"usagePage", device.usage_page},
        {"usage", device.usage},
        {"interfaceNumber", device.interface_number},
        {"busType", static_cast<int>(device.bus_type)},
        {"inputReportByteLength", caps ? QVariant(caps->InputReportByteLength) : QVariant{}},
        {"outputReportByteLength", caps ? QVariant(caps->OutputReportByteLength) : QVariant{}},
        {"featureReportByteLength", caps ? QVariant(caps->FeatureReportByteLength) : QVariant{}}
    };
}

bool Hid::handleReadyRead(const int timeout, const QString &logFormat) {
    const int size = hid_read_timeout(m_device, reinterpret_cast<unsigned char *>(m_inputReport.data()), m_inputReport.size(), timeout);
    if (size == 0) return false;
    if (size < 0) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString::fromWCharArray(hid_read_error(m_device)));
        close();
        return false;
    }
    const auto data = QByteArray::fromRawData(m_inputReport.constData(), size);
    if (m_buffer.write(data) != size) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "buffer overflow");
        close();
        return false;
    }
    handleLog(LogType::Receive, data, logFormat);
    emit readyRead();
    return true;
}

void Hid::handleLog(const LogType::Value type, const QByteArray &data, const QString &logFormat) {
    QString message{};
    const auto format = logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat;
    if (format == "raw") {
        message.reserve(data.size() * 4);
        for (const char c: data) message += QString("\\x%1").arg(static_cast<quint8>(c), 2, 16, QChar('0'));
    } else if (format == "hex") message = data.toHex(' ').toUpper();
    else if (format == "ascii") message = QString::fromLatin1(data);
    else message = QString::fromUtf8(data);

    const auto portName = m_portConfig["portName"].toString();
    if (type == LogType::Transmit) emit appendLog(type, QString("[%1] -&gt;").arg(portName), message);
    else emit appendLog(type, QString("[%1] &lt;-").arg(portName), message);
}
