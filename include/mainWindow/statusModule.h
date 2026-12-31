#ifndef UNICOMM_STATUSMODULE_H
#define UNICOMM_STATUSMODULE_H

#include <QQuickWidget>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>

struct BackgroundTask {
    QString message{};
    int percentage{-1};
    std::function<void()> abort{};
    std::function<void()> trigger{};
    int taskId{};
};

class StatusModule : public QQuickWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("StatusModule is created by C++.")
    Q_PROPERTY(QVariantList tasks READ tasksGet NOTIFY tasksChanged)

public:
    explicit StatusModule(QWidget *parent = nullptr);

    ~StatusModule() override;

    void frontendInit();

    [[nodiscard]] QVariantList tasksGet() const;

    Q_INVOKABLE [[nodiscard]] QStringList documentPathGet(const QUrl &documentUrl) const;

    [[nodiscard]] int backgroundAppend(BackgroundTask task);

    void backgroundRemove(int taskId);

    void backgroundRefresh(int taskId, const QString &message, int percentage = -1);

    Q_INVOKABLE void backgroundAbort(int taskId) const;

    Q_INVOKABLE void backgroundTrigger(int taskId) const;

signals:
    void tasksChanged();

private:
    [[nodiscard]] qsizetype taskIndexGet(int taskId) const;

    int m_taskId{};
    QList<BackgroundTask> m_tasks{};
};

#endif //UNICOMM_STATUSMODULE_H
