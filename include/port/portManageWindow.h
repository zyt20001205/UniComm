#ifndef UNICOMM_PORTMANAGEWINDOW_H
#define UNICOMM_PORTMANAGEWINDOW_H

#include <QFuture>
#include <QQuickImageProvider>
#include <QQuickView>
#include <QStandardItemModel>
#include <QStringList>
#include <QVariantList>
#include <QVideoSink>

#include "port/module/imageProcess.h"
#include "types/portTypes.h"

class ImageProvider;

class VisionSource;

class PortManageWindow : public QQuickView {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("PortManageWindow is created by C++.")
    Q_PROPERTY(QVariantHash config MEMBER m_config NOTIFY configChanged)
    Q_PROPERTY(int previewIndex MEMBER m_previewIndex NOTIFY previewIndexChanged)
    Q_PROPERTY(QVariantList serialPorts READ serialPortsGet NOTIFY serialPortsChanged)
    Q_PROPERTY(QStringList localHosts READ localHostsGet NOTIFY localHostsChanged)
    Q_PROPERTY(QStringList visionSources READ visionSourcesGet NOTIFY visionSourcesChanged)
    Q_PROPERTY(QStringList yoloClasses READ yoloClassesGet CONSTANT)
    Q_PROPERTY(QVariantList bluetoothPeripherals READ bluetoothPeripheralsGet NOTIFY bluetoothPeripheralsChanged)
    Q_PROPERTY(QAbstractItemModel *bluetoothServices READ bluetoothServicesGet CONSTANT)
    Q_PROPERTY(QString bluetoothServiceAddress READ bluetoothServiceAddressGet NOTIFY bluetoothServicesChanged)
    Q_PROPERTY(QAbstractItemModel *hidDevices READ hidDevicesGet CONSTANT)

public:
    PortManageWindow();

    ~PortManageWindow() override;

    void frontendInit();

    void open(const QJsonObject &portConfig = QJsonObject());

    Q_INVOKABLE void typeSelect(PortType::Value type);

    Q_INVOKABLE void save();

    Q_INVOKABLE void bleConnect(const QVariant &peripheral);

    Q_INVOKABLE void visionCapture(QVideoSink *videoSink);

signals:
    void configChanged();

    void previewIndexChanged();

    void previewReady(const QUrl &source, const QVariantHash &recognition);

    void serialPortsChanged();

    void localHostsChanged();

    void visionSourcesChanged();

    void bluetoothPeripheralsChanged();

    void bluetoothServicesChanged();

    void insertPort(int index, const QJsonObject &portConfig, const QString &undoGroupId);

    void editPort(const QString &oldPortName, const QJsonObject &portConfig);

private:
    [[nodiscard]] QVariantList serialPortsGet() const;

    [[nodiscard]] QStringList localHostsGet() const;

    [[nodiscard]] QStringList visionSourcesGet() const;

    [[nodiscard]] QStringList yoloClassesGet() const;

    [[nodiscard]] QVariantList bluetoothPeripheralsGet() const;

    [[nodiscard]] QAbstractItemModel *bluetoothServicesGet() const;

    [[nodiscard]] QString bluetoothServiceAddressGet() const;

    [[nodiscard]] QAbstractItemModel *hidDevicesGet() const;

    void serialPortRefresh();

    void localHostRefresh();

    void visionRefresh();

    void previewLoad();

    void bleRefresh();

    void hidRefresh();

    QVariantList m_serialPorts{};
    QStringList m_localHosts{};
    QStringList m_visionSources{};
    QVariantList m_bluetoothPeripherals{};
    QStandardItemModel *m_bluetoothServices{};
    QString m_bluetoothServiceAddress{};
    QFuture<void> m_bleScanFuture{};
    QFuture<QVariantList> m_bleConnectFuture{};
    QStandardItemModel *m_hidDevices{};
    QFuture<QVariantList> m_hidFuture{};
    VisionSource *m_source{};
    ImageProvider *m_imageProvider{};
    ImageProcess m_previewProcess{};
    QFuture<ImageProcess::ProcessResult> m_previewFuture{};
    int m_previewIndex{-1};
    QString m_oldPortName{};
    QVariantHash m_config{};
};

class ImageProvider final: public QQuickImageProvider {
    Q_OBJECT

public:
    explicit ImageProvider();

    ~ImageProvider() = default;

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;

    void setPreview(const QImage &image);

private:
    QPixmap m_preview{};
};

#endif //UNICOMM_PORTMANAGEWINDOW_H
