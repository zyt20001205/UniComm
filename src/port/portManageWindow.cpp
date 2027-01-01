#include "port/portManageWindow.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QQmlEngine>
#include <QQuickItem>
#include <QUuid>
#include <QVideoFrame>
#include <QtConcurrentRun>
#include <algorithm>
#include <exception>
#include <utility>

#include "mainWindow/mainWindow.h"
#include "mainWindow/toastModule.h"
#include "core/globalManager.h"
#include "port/bluetoothLe.h"
#include "port/hid.h"
#include "port/module/visionSource.h"
#include "port/portModule.h"

// public
PortManageWindow::PortManageWindow()
    : QQuickView(g_globalManager->engineGet(), nullptr),
      m_bluetoothServices(new QStandardItemModel(this)),
      m_hidDevices(new QStandardItemModel(this)),
      m_imageProvider(new ImageProvider()) {
    connect(this, &PortManageWindow::configChanged, this, &PortManageWindow::previewLoad);
    connect(this, &PortManageWindow::previewIndexChanged, this, &PortManageWindow::previewLoad);
    connect(this, &QWindow::visibleChanged, this, [this](const bool visible) { if (!visible) visionCapture(nullptr); });
    m_bluetoothServices->setItemRoleNames({
        {Qt::DisplayRole, "uuid"},
        {Qt::UserRole + 1, "capabilities"},
        {Qt::UserRole + 2, "name"},
        {Qt::UserRole + 3, "shortUuid"}
    });
    m_hidDevices->setItemRoleNames({
        {Qt::DisplayRole, "name"},
        {Qt::ToolTipRole, "details"},
        {Qt::UserRole + 1, "path"},
        {Qt::UserRole + 2, "deviceName"},
        {Qt::UserRole + 3, "reports"},
        {Qt::UserRole + 4, "identifier"}
    });
}

PortManageWindow::~PortManageWindow() {
    visionCapture(nullptr);
    m_previewFuture.waitForFinished();
    m_bleScanFuture.waitForFinished();
    m_bleConnectFuture.waitForFinished();
    m_hidFuture.waitForFinished();
}

void PortManageWindow::frontendInit() {
    setTitle(tr("Manage Port"));
    setTransientParent(g_globalManager->mainWindowGet()->windowHandle());
    engine()->addImageProvider("capture", m_imageProvider);

    setInitialProperties({{"portManageWindow", QVariant::fromValue(this)}});
    setResizeMode(SizeRootObjectToView);
    setSource(QUrl("qrc:/qml/port/portManageWindow.qml"));
}

void PortManageWindow::open(const QJsonObject &portConfig) {
    serialPortRefresh();
    localHostRefresh();
    visionRefresh();
    bleRefresh();
    hidRefresh();
    m_oldPortName = portConfig["portName"].toString();
    if (portConfig.isEmpty()) {
        m_config.clear();
        typeSelect(PortType::SerialPort);
    } else {
        m_config = portConfig.toVariantHash();
        const auto type = static_cast<PortType::Value>(portConfig["portType"].toInt());
        if (type == PortType::BluetoothLe) {
            const auto adapterAddress = portConfig["adapterAddress"].toString();
            auto address = portConfig["peripheralAddress"].toString();
            bool found = false;
            for (auto &peripheral: m_bluetoothPeripherals) {
                auto current = peripheral.toHash();
                const auto currentAddress = current.value("peripheralAddress").toString();
                if (currentAddress.compare(address, Qt::CaseInsensitive) != 0) continue;
                address = currentAddress;
                if (current.value("adapterAddress").toString().compare(adapterAddress, Qt::CaseInsensitive) != 0) {
                    current["adapterAddress"] = adapterAddress;
                    current.remove("peripheral");
                    peripheral = current;
                    emit bluetoothPeripheralsChanged();
                }
                found = true;
                break;
            }
            if (!found) {
                m_bluetoothPeripherals.append(QVariantHash{{"adapterAddress", adapterAddress}, {"peripheralAddress", address}, {"name", ""}, {"display", address}});
                emit bluetoothPeripheralsChanged();
            }
            m_config["peripheralAddress"] = address;
        }
        emit configChanged();
    }
    rootObject()->setProperty("pageIndex", portConfig.isEmpty() ? 0 : 1);
    resize(600, 500);
    show();
}

void PortManageWindow::typeSelect(const PortType::Value type) {
    if (!m_config.isEmpty() && m_config.value("portType").toInt() == type) return;
    m_config = {{"portType", type}};
    if (type != PortType::Vision) {
        m_config.insert("logFormat", "utf-8");
        m_config.insert("bufferSize", 65536);
        m_config.insert("overflowPolicy", OverflowPolicy::Close);
    }
    switch (type) {
        case PortType::SerialPort: {
            const auto device = m_serialPorts.value(0).toHash();
            const auto deviceName = device.value("deviceName").toString();
            const auto name = device.value("name").toString();
            m_config.insert("deviceName", deviceName);
            m_config.insert("portName", name.isEmpty() ? deviceName : name);
            break;
        }
        case PortType::Vision: {
            const auto source = m_visionSources.value(0);
            m_config.insert("source", source);
            m_config.insert("portName", source);
            m_config.insert("rois", QVariantList{});
            m_config.insert("pipeline", QVariantList{});
            m_config.insert("recognition", QVariantHash{{"mode", RecognitionMethod::OCR}, {"detection", false}});
            break;
        }
        case PortType::TcpClient:
        case PortType::SslClient:
        case PortType::WebSocketClient:
            m_config.insert("remoteHost", "");
            m_config.insert("remotePort", type == PortType::SslClient ? 443 : type == PortType::WebSocketClient ? 80 : 0);
            break;
        case PortType::TcpServer:
        case PortType::SslServer:
        case PortType::WebSocketServer:
        case PortType::UdpSocket:
            m_config.insert("localHost", m_localHosts.value(0));
            m_config.insert("localPort", type == PortType::SslServer ? 443 : type == PortType::WebSocketServer ? 80 : 0);
            if (type == PortType::UdpSocket) {
                m_config.insert("remoteHost", "");
                m_config.insert("remotePort", 0);
            }
            break;
        case PortType::BluetoothLe:
            m_config.insert("adapterAddress", "");
            m_config.insert("peripheralAddress", "");
            break;
        case PortType::Hid:
            m_config.insert("path", "");
            break;
        default: break;
    }
    emit configChanged();
}

void PortManageWindow::save() {
    QJsonObject portConfig = QJsonObject::fromVariantHash(m_config);
    if (portConfig["portType"].toInt() == PortType::Vision) {
        const auto draft = portConfig.value("recognition").toObject();
        const auto mode = draft.value("mode").toInt(RecognitionMethod::OCR);
        QJsonObject recognition{{"mode", mode}};
        switch (mode) {
            case RecognitionMethod::OCR:
                recognition["detection"] = draft.value("detection").toBool();
                break;
            case RecognitionMethod::YOLO:
                recognition["minConfidence"] = draft.value("minConfidence").toInt(35);
                recognition["classes"] = draft.value("classes").toArray();
                break;
            case RecognitionMethod::TemplateMatch:
                if (draft.value("template").toString().isEmpty()) return;
                recognition["template"] = draft.value("template");
                break;
            case RecognitionMethod::Corner:
                recognition["algorithm"] = draft.value("algorithm").toInt(CornerAlgorithm::ShiTomasi);
                break;
            default: break;
        }
        portConfig = {
            {"portType", PortType::Vision},
            {"portName", portConfig.value("portName")},
            {"source", portConfig.value("source")},
            {"rois", portConfig.value("rois").toArray()},
            {"pipeline", portConfig.value("pipeline").toArray()},
            {"recognition", recognition}
        };
    }
    visionCapture(nullptr);
    if (m_oldPortName.isEmpty()) {
        emit insertPort(-1, portConfig, {});
    } else {
        emit editPort(m_oldPortName, portConfig);
    }
    hide();
}

void PortManageWindow::bleConnect(const QVariant &peripheral) {
    if (m_bleConnectFuture.isRunning() || !peripheral.canConvert<SimpleBLE::Peripheral>()) return;
    m_bluetoothServiceAddress = QString::fromStdString(peripheral.value<SimpleBLE::Peripheral>().address());
    m_bluetoothServices->clear();
    emit bluetoothServicesChanged();
    m_bleConnectFuture = QtConcurrent::run([peripheral] {
        try {
            return BluetoothLe::discoverServices(peripheral);
        } catch (const std::exception &exception) {
            qWarning("Bluetooth service discovery failed: %s", exception.what());
        } catch (...) {
            qWarning("Bluetooth service discovery failed");
        }
        return QVariantList{};
    });
    m_bleConnectFuture.then(this, [this, address = m_bluetoothServiceAddress](const QVariantList &services) {
        if (m_bluetoothServiceAddress != address) return;
        m_bluetoothServices->clear();
        for (const auto &service: services) {
            const auto data = service.toHash();
            auto *serviceItem = new QStandardItem(data.value("uuid").toString());
            serviceItem->setEditable(false);
            serviceItem->setData(QStringList{}, Qt::UserRole + 1);
            serviceItem->setData(data.value("name"), Qt::UserRole + 2);
            serviceItem->setData(data.value("shortUuid"), Qt::UserRole + 3);
            for (const auto &characteristic: data.value("characteristics").toList()) {
                const auto characteristicData = characteristic.toHash();
                auto *characteristicItem = new QStandardItem(characteristicData.value("uuid").toString());
                characteristicItem->setEditable(false);
                characteristicItem->setData(characteristicData.value("capabilities"), Qt::UserRole + 1);
                characteristicItem->setData(characteristicData.value("name"), Qt::UserRole + 2);
                characteristicItem->setData(characteristicData.value("shortUuid"), Qt::UserRole + 3);
                for (const auto &descriptor: characteristicData.value("descriptors").toList()) {
                    const auto descriptorData = descriptor.toHash();
                    auto *descriptorItem = new QStandardItem(descriptorData.value("uuid").toString());
                    descriptorItem->setEditable(false);
                    descriptorItem->setData(QStringList{}, Qt::UserRole + 1);
                    descriptorItem->setData(descriptorData.value("name"), Qt::UserRole + 2);
                    descriptorItem->setData(descriptorData.value("shortUuid"), Qt::UserRole + 3);
                    characteristicItem->appendRow(descriptorItem);
                }
                serviceItem->appendRow(characteristicItem);
            }
            m_bluetoothServices->appendRow(serviceItem);
        }
        emit bluetoothServicesChanged();
    });
}

void PortManageWindow::visionCapture(QVideoSink *videoSink) {
    if (!videoSink) {
        if (m_source) m_source->stop();
        return;
    }
    const auto source = m_config.value("source").toString();
    if (!m_source || m_source->source() != source || m_source->sink() != videoSink) {
        delete std::exchange(m_source, nullptr);
        m_source = new VisionSource(source, videoSink, this);
        connect(m_source, &VisionSource::errorOccurred, this, [](int, const QString &reason) {
            g_globalManager->toastModuleGet()->show(ToastLevel::Error, tr("Vision Preview"), reason);
        });
        connect(videoSink, &QVideoSink::videoFrameChanged, m_source, [this] { previewLoad(); });
    }
    m_source->start();
}

// private
void PortManageWindow::previewLoad() {
    if (!m_source || !m_source->sink() || m_previewIndex < 0 || m_previewFuture.isRunning()) return;
    const auto rois = m_config.value("rois").toList();
    if (!rois.isEmpty() && m_previewIndex >= rois.size()) return;
    const QImage image = m_source->sink()->videoFrame().toImage();
    if (image.isNull()) return;
    const QJsonObject config{
        {"rois", rois.isEmpty() ? QJsonArray{} : QJsonArray{QJsonValue::fromVariant(rois.at(m_previewIndex))}},
        {"pipeline", QJsonArray::fromVariantList(m_config.value("pipeline").toList())},
        {"recognition", QJsonObject::fromVariantHash(m_config.value("recognition").toHash())}
    };
    m_previewFuture = QtConcurrent::run([this, image, config] {
        try {
            m_previewProcess.configSet(config);
            return m_previewProcess.process(image).value(0);
        } catch (const std::exception &error) {
            ImageProcess::ProcessResult result;
            result.result.insert("text", QString::fromUtf8(error.what()));
            return result;
        }
    });
    m_previewFuture.then(m_source, [this](const ImageProcess::ProcessResult &result) {
        if (!m_source->isActive()) return;
        m_imageProvider->setPreview(result.pipelineFrame);
        const QUrl source = result.pipelineFrame.isNull()
                                ? QUrl("qrc:/icon/null.svg")
                                : QUrl("image://capture/" + QUuid::createUuid().toString(QUuid::WithoutBraces));
        emit previewReady(source, result.result);
    });
}

QVariantList PortManageWindow::serialPortsGet() const {
    return m_serialPorts;
}

QStringList PortManageWindow::localHostsGet() const {
    return m_localHosts;
}

QStringList PortManageWindow::visionSourcesGet() const {
    return m_visionSources;
}

QStringList PortManageWindow::yoloClassesGet() const {
    auto classes = ImageProcess::yoloClasses();
    classes.sort();
    return classes;
}

QVariantList PortManageWindow::bluetoothPeripheralsGet() const {
    return m_bluetoothPeripherals;
}

QAbstractItemModel *PortManageWindow::bluetoothServicesGet() const {
    return m_bluetoothServices;
}

QString PortManageWindow::bluetoothServiceAddressGet() const {
    return m_bluetoothServiceAddress;
}

QAbstractItemModel *PortManageWindow::hidDevicesGet() const {
    return m_hidDevices;
}

void PortManageWindow::serialPortRefresh() {
    auto serialPorts = PortModule::portEnumerate(PortType::SerialPort);
    for (auto &port: serialPorts) {
        auto &device = get<QVariantHash>(port);
        const auto deviceName = device.value("deviceName").toString();
        const auto name = device.value("name").toString();
        device.insert("display", name.isEmpty() ? deviceName : QString("%1 \u00b7 %2").arg(deviceName, name));
    }
    if (m_serialPorts == serialPorts) return;
    m_serialPorts = serialPorts;
    emit serialPortsChanged();
}

void PortManageWindow::localHostRefresh() {
    QStringList localHosts{};
    for (const auto &host: PortModule::portEnumerate(PortType::TcpServer)) localHosts.append(host.toHash().value("localHost").toString());
    if (m_localHosts == localHosts) return;
    m_localHosts = localHosts;
    emit localHostsChanged();
}

void PortManageWindow::visionRefresh() {
    QStringList visionSources{};
    for (const auto &device: PortModule::portEnumerate(PortType::Vision)) visionSources.append(device.toHash().value("source").toString());
    if (m_visionSources == visionSources) return;
    m_visionSources = visionSources;
    emit visionSourcesChanged();
}

void PortManageWindow::bleRefresh() {
    m_bluetoothServices->clear();
    m_bluetoothServiceAddress.clear();
    emit bluetoothServicesChanged();
    if (m_bleScanFuture.isRunning()) return;
    m_bluetoothPeripherals.clear();
    emit bluetoothPeripheralsChanged();
    m_bleScanFuture = QtConcurrent::run([this] {
        try {
            BluetoothLe::enumerate([this](QVariantHash device) {
                QMetaObject::invokeMethod(this, [this, device = std::move(device)] {
                    const auto address = device.value("peripheralAddress").toString();
                    for (auto &peripheral: m_bluetoothPeripherals) {
                        auto current = peripheral.toHash();
                        if (current.value("peripheralAddress").toString().compare(address, Qt::CaseInsensitive) != 0) continue;
                        if (current.value("adapterAddress").toString().compare(device.value("adapterAddress").toString(), Qt::CaseInsensitive) != 0) return;
                        if (current.value("peripheral").isValid() && (device.value("name").toString().isEmpty() || current.value("name") == device.value("name")))
                            return;
                        auto updated = device;
                        updated["peripheralAddress"] = current.value("peripheralAddress");
                        if (device.value("name").toString().isEmpty()) {
                            updated["name"] = current.value("name");
                            updated["display"] = current.value("display");
                        }
                        peripheral = updated;
                        emit bluetoothPeripheralsChanged();
                        return;
                    }
                    m_bluetoothPeripherals.append(device);
                    emit bluetoothPeripheralsChanged();
                }, Qt::QueuedConnection);
            });
        } catch (const std::exception &exception) {
            qWarning("Bluetooth discovery failed: %s", exception.what());
        } catch (...) {
            qWarning("Bluetooth discovery failed");
        }
    });
}

void PortManageWindow::hidRefresh() {
    if (m_hidFuture.isRunning()) return;
    m_hidDevices->clear();
    m_hidFuture = QtConcurrent::run(Hid::enumerate);
    m_hidFuture.then(this, [this](QVariantList devices) {
        std::ranges::sort(devices, {}, [](const QVariant &device) { return device.toHash().value("path").toString(); });
        QHash<QString, QStandardItem *> groups;
        for (const auto &device: devices) {
            const auto data = device.toHash();
            const auto path = data.value("path").toString();
            const auto container = data.value("containerId").toString();
            const auto id = QString::asprintf("%04X:%04X", data.value("vendorId").toUInt(), data.value("productId").toUInt());
            auto *&group = groups[container.isEmpty() ? path : container + '/' + id];
            if (!group) {
                auto name = data.value("product").toString().trimmed();
                const auto manufacturer = data.value("manufacturer").toString().trimmed();
                if (!name.startsWith(manufacturer, Qt::CaseInsensitive)) name = (manufacturer + ' ' + name).trimmed();
                group = new QStandardItem(name.isEmpty() ? tr("HID Device") : name);
                group->setToolTip(container);
                group->setData(QString{}, Qt::UserRole + 1);
                group->setData(name.isEmpty() ? id : name, Qt::UserRole + 2);
                group->setData(QStringList{}, Qt::UserRole + 3);
                group->setData(id, Qt::UserRole + 4);
                m_hidDevices->appendRow(group);
            }

            const auto usageId = QString::asprintf("%04X:%04X", data.value("usagePage").toUInt(), data.value("usage").toUInt());
            const auto interfaceNumber = data.value("interfaceNumber").toInt();
            QStringList reports;
            if (const auto length = data.value("inputReportByteLength").toInt()) reports.append(QString("IN %1").arg(length));
            if (const auto length = data.value("outputReportByteLength").toInt()) reports.append(QString("OUT %1").arg(length));
            if (const auto length = data.value("featureReportByteLength").toInt()) reports.append(QString("F %1").arg(length));

            auto *item = new QStandardItem(usageId);
            item->setToolTip(usageId + '\n' + path);
            item->setData(path, Qt::UserRole + 1);
            item->setData(group->data(Qt::UserRole + 2), Qt::UserRole + 2);
            item->setData(reports, Qt::UserRole + 3);
            item->setData(interfaceNumber < 0 ? QString{} : QString("IF %1").arg(interfaceNumber), Qt::UserRole + 4);
            group->appendRow(item);
        }
    });
}

// public
ImageProvider::ImageProvider()
    : QQuickImageProvider(Pixmap) {
}

QPixmap ImageProvider::requestPixmap(const QString &, QSize *, const QSize &) {
    return m_preview;
}

void ImageProvider::setPreview(const QImage &image) {
    m_preview = QPixmap::fromImage(image);
}
