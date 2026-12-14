#ifndef UNICOMM_UI_QMLBRIDGE_H
#define UNICOMM_UI_QMLBRIDGE_H

#include <QObject>
#include <QVariantList>

class QQuickWidget;

class UiQmlBridge final : public QObject {
    Q_OBJECT

public:
    UiQmlBridge(QQuickWidget *widget, const QStringList &names);

signals:
    void request(int id, const QString &name, const QVariantList &args);

    void response(int id, const QVariant &value, const QString &error);
};

#endif //UNICOMM_UI_QMLBRIDGE_H
