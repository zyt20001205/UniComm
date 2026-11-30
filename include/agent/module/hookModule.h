#ifndef UNICOMM_HOOKMODULE_H
#define UNICOMM_HOOKMODULE_H

#include <QJsonArray>
#include <QObject>
#include <QVariantList>

class HookModule final : public QObject {
    Q_OBJECT

public:
    struct Event {
        enum {
            TurnStart,
            PermissionRequest,
            UserInputRequest,
            TurnFinish
        };
    };

    explicit HookModule(const QJsonArray &config, QObject *parent = nullptr);

    [[nodiscard]] QVariantList hooksGet() const;

    [[nodiscard]] const QJsonArray &configGet() const;

    void hookEnabledSet(int event, bool enabled);

    void hookScriptInsert(int event, const QUrl &documentUrl);

    void hookScriptRemove(int event, const QUrl &documentUrl);

    void hookRun(int event) const;

signals:
    void hooksChanged();

private:
    [[nodiscard]] QVariantList scriptsGet(int event) const;

    QJsonArray m_config{};
};

#endif //UNICOMM_HOOKMODULE_H
