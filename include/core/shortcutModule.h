#ifndef UNICOMM_SHORTCUTMODULE_H
#define UNICOMM_SHORTCUTMODULE_H

#include <QJsonObject>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class ShortcutModule final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ShortcutModule is created by C++.")
    Q_PROPERTY(QJsonObject defaults READ defaultConfig CONSTANT)
    Q_PROPERTY(QJsonObject workspace READ workspaceGet NOTIFY workspaceChanged)

public:
    explicit ShortcutModule(QObject *parent = nullptr);

    [[nodiscard]] static QJsonObject defaultConfig();

    [[nodiscard]] QJsonObject workspaceGet() const {
        return m_workspace;
    }

    void shortcutConfigSave() const;

signals:
    void workspaceChanged();

private:
    QJsonObject m_workspace{};
};

#endif //UNICOMM_SHORTCUTMODULE_H
