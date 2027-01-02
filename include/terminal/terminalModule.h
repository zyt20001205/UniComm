#ifndef UNICOMM_TERMINALMODULE_H
#define UNICOMM_TERMINALMODULE_H

#include <memory>

#include <QJsonObject>
#include <QObject>
#include <QVariantList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/terminalTypes.h"

class QQuickView;
class QWidget;

class TerminalPage;

class TerminalModule : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("TerminalModule is created by C++.")
    Q_MOC_INCLUDE("terminal/terminalPage.h")
    Q_PROPERTY(QVariantList terminals READ terminalsGet NOTIFY terminalsChanged)

public:
    explicit TerminalModule(QWidget *parent = nullptr);

    ~TerminalModule() override;

    void frontendInit() const;

    void terminalConfigSave() const;

    Q_INVOKABLE void terminalManage() const;

    [[nodiscard]] QVariantList terminalsGet() const;

    Q_INVOKABLE void terminalSave(const QVariantList &terminals);

    [[nodiscard]] TerminalPage *terminalConstruct(const QUrl &terminalUrl, TerminalBackend::Value backend = TerminalBackend::Process);

    Q_INVOKABLE TerminalPage *terminalOpen(const QString &id, TerminalBackend::Value backend = TerminalBackend::Process, bool preserveCurrentTab = false);

    void terminalRecycle() const;

    void terminalClose(const QString &id) const;

    void terminalWrite(const QString &id, const QByteArray &data) const;

signals:
    void terminalsChanged();

private:
    QJsonObject m_config{};
    std::unique_ptr<QQuickView> m_manageWindow{};

    QHash<QString, TerminalPage *> m_terminalPageHash{};
};

#endif //UNICOMM_TERMINALMODULE_H
