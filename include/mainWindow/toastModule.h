#ifndef UNICOMM_TOASTMODULE_H
#define UNICOMM_TOASTMODULE_H

#include <functional>
#include <QQuickView>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/toastTypes.h"

class QQmlEngine;

struct ToastAction {
    QString text;
    std::function<void()> callback;
};

class ToastModule final : public QQuickView {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ToastModule is created by C++.")

public:
    explicit ToastModule(QQmlEngine *engine, QWindow &owner);

    Q_INVOKABLE void show(int level, const QString &title, const QString &text = {}, int duration = 0);

    void show(int level, const QString &title, const QString &text, QList<ToastAction> actions, int duration = 0);

    Q_INVOKABLE void actionTrigger(int actionGroupId, int actionIndex);

    Q_INVOKABLE void actionRemove(int actionGroupId);

private:
    void geometryUpdate();

    QWindow &m_owner;
    QObject *m_root{};
    int m_actionGroupId{};
    QHash<int, QList<std::function<void()> > > m_callbackGroups{};
};

#endif //UNICOMM_TOASTMODULE_H
