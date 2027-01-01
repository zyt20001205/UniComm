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
      m_portConfig(portConfig) {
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
    result.insert("bufferSize", m_portConfig["bufferSize"].toInt());
    result.insert("bufferUsed", m_buffer ? m_buffer->used() : 0);
    result.insert("overflowPolicy", m_portConfig["overflowPolicy"].toInt());
    return result;
}

bool Hid::open() {
    if (m_device) return true;
    m_buffer = std::make_shared<RingBuffer>(m_portConfig["bufferSize"].toInt(), m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::DropOldest);
    const auto portName = m_portConfig["portName"].toString();
    m_device = hid_open_path(m_portConfig["path"].toString().toUtf8().constData());
    if (!m_device) {
        m_buffer->close();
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
                if (!handleReadyRead()) break;
            }
        });
    }
    if (!m_inputReport.isEmpty()) m_timer->start(10);
    emit refreshPort(portName, true);
    emit appendLog(LogType::Info, QString("[%1]").arg(portName), "opened");
    return true;
}

void Hid::close() {
    if (m_buffer) m_buffer->close();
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
    if (m_buffer) m_buffer->clear();
}

bool Hid::write(const QByteArray &txData, const QString &logFormat) {
    const auto prefix = QString("[%1]").arg(m_portConfig["portName"].toString());
    if (!m_device) {
        emit appendLog(LogType::Error, prefix, "not opened");
        return false;
    }
    const int maximum = m_deviceInfo.value("outputReportByteLength").toInt();
    if (txData.isEmpty() || txData.size() > maximum) {
        emit appendLog(LogType::Error, prefix, QString("invalid output report length: %1 (maximum %2)").arg(txData.size()).arg(maximum));
        return false;
    }
    const int written = hid_write(m_device, reinterpret_cast<const unsigned char *>(txData.constData()), txData.size());
    if (written < txData.size()) {
        emit appendLog(LogType::Error, prefix, written < 0 ? QString::fromWCharArray(hid_error(m_device)) : QStringLiteral("incomplete output report"));
        return false;
    }
    handleLog(LogType::Transmit, txData, logFormat);
    return true;
}

// protected
std::shared_ptr<RingBuffer> Hid::bufferGet(const QStringList &) {
    return m_buffer;
}

// private
QVariant Hid::containerId(const QString &path) {
    wchar_t instanceId[MAX_DEVICE_ID_LEN]{};
    DEVPROPTYPE type{};
    ULONG size = sizeof(instanceId);
    if (CM_Get_Device_Interface_PropertyW(path.toStdWString().c_str(), &DEVPKEY_Device_InstanceId, &type, reinterpret_cast<PBYTE>(instanceId), &size, 0) != CR_SUCCESS
        || type != DEVPROP_TYPE_STRING)
        return {};

    DEVINST node{};
    if (CM_Locate_DevNodeW(&node, instanceId, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) return {};

    GUID id{};
    size = sizeof(id);
    if (CM_Get_DevNode_PropertyW(node, &DEVPKEY_Device_ContainerId, &type, reinterpret_cast<PBYTE>(&id), &size, 0) != CR_SUCCESS || type != DEVPROP_TYPE_GUID)
        return {};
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

bool Hid::handleReadyRead() {
    const int size = hid_read_timeout(m_device, reinterpret_cast<unsigned char *>(m_inputReport.data()), m_inputReport.size(), 0);
    if (size == 0) return false;
    if (size < 0) {
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), QString::fromWCharArray(hid_read_error(m_device)));
        close();
        return false;
    }
    const QByteArray rxData(m_inputReport.constData(), size);
    if (m_buffer->write(rxData) != size) {
        if (m_buffer->isClosed()) return false;
        emit appendLog(LogType::Error, QString("[%1]").arg(m_portConfig["portName"].toString()), "buffer overflow");
        if (m_portConfig["overflowPolicy"].toInt() == OverflowPolicy::Close) close();
        return false;
    }
    handleLog(LogType::Receive, rxData);
    emit readyRead();
    return true;
}

void Hid::handleLog(const LogType::Value type, const QByteArray &data, const QString &logFormat) {
    const auto prefix = QString("[%1] %2").arg(m_portConfig["portName"].toString(), type == LogType::Transmit ? "-&gt;" : "&lt;-");
    emit appendData(type, prefix, data, logFormat.isEmpty() ? m_portConfig["logFormat"].toString() : logFormat);
}
