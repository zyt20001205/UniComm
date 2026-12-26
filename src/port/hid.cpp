#include "port/hid.h"

#include <QScopeGuard>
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
    result.insert("bufferSize", QString::number(m_portConfig["bufferSize"].toInt()));
    return result;
}

bool Hid::open() {
    if (m_device) return true;
    const auto portName = m_portConfig["portName"].toString();
    m_device = hid_open_path(m_portConfig["path"].toString().toUtf8().constData());
    if (!m_device) {
        const auto error = QString::fromWCharArray(hid_error(nullptr));
        emit refreshPort(portName, false);
        emit appendLog(LogType::Error, QString("[%1]").arg(portName), QString("open failed: %1").arg(error));
        return false;
    }
    if (const auto *device = hid_get_device_info(m_device)) m_deviceInfo = deviceInfo(*device);
    emit refreshPort(portName, true);
    emit appendLog(LogType::Info, QString("[%1]").arg(portName), "opened");
    return true;
}

void Hid::close() {
    if (!m_device) return;
    hid_close(m_device);
    m_device = nullptr;
    m_deviceInfo.clear();
    const auto portName = m_portConfig["portName"].toString();
    emit refreshPort(portName, false);
    emit appendLog(LogType::Info, QString("[%1]").arg(portName), "closed");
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
