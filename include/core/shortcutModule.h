#ifndef UNICOMM_SHORTCUTMODULE_H
#define UNICOMM_SHORTCUTMODULE_H

#include <QJsonObject>
#include <QObject>
#include <QVariantHash>
#include <QtQmlIntegration/qqmlintegration.h>

class ShortcutModule final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ShortcutModule is created by C++.")
    Q_PROPERTY(QJsonObject default READ defaultGet CONSTANT)
    Q_PROPERTY(QJsonObject config READ configGet NOTIFY configChanged)

public:
    explicit ShortcutModule(QObject *parent = nullptr);

    [[nodiscard]] static QJsonObject defaultGet();

    [[nodiscard]] QJsonObject configGet() const {
        return m_config;
    }

    void configSet(const QJsonObject &config) {
        m_config = config;
        emit configChanged();
    }

    [[nodiscard]] static QVariantHash conflictGet(const QVariantHash &config);

    void shortcutConfigSave() const;

signals:
    void configChanged();

private:
    QJsonObject m_config{};
};

#endif //UNICOMM_SHORTCUTMODULE_H
