#ifndef UNICOMM_UI_QML_H
#define UNICOMM_UI_QML_H

#include <QPointer>
#include <QUrl>
#include <QVariantList>
#include <sol/protected_function.hpp>
#include <sol/table.hpp>

#include <string>

class QQuickView;
class Ui;

class UiQmlBridge final : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;

signals:
    void request(int id, const QString &name, const QVariantList &args);

    void reply(int id, const QVariant &value, const QString &error);
};

class UiQml final : public QObject {
    Q_OBJECT

public:
    UiQml(const sol::optional<std::string> &title, const std::string &path, const sol::table &handlers, Ui *owner);

    void open();

    void close() const;

    void set(const std::string &name, const sol::object &value) const;

signals:
    void reply(int id, const QVariant &value, const QString &error) const;

private:
    void invoke(int id, const QString &name, const QVariantList &args) const;

    QPointer<QQuickView> m_window{};
    QString m_title{};
    QUrl m_source{};
    QMap<QString, sol::protected_function> m_handlers{};
};

#endif //UNICOMM_UI_QML_H
