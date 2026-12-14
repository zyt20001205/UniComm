#ifndef UNICOMM_UI_PAGE_H
#define UNICOMM_UI_PAGE_H

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <sol/protected_function.hpp>
#include <sol/table.hpp>

#include <string>

class Task;
class Ui;

class UiPage : public QObject {
    Q_OBJECT

public:
    UiPage(const std::string &path, const sol::table &handlers, Ui *owner);

signals:
    void response(int id, const QVariant &value, const QString &error) const;

    void stdOut(const QByteArray &data) const;

    void stdErr(const QByteArray &data) const;

protected:
    void request(int id, const QString &name, const QVariantList &args);

    QUrl m_source{};
    QMap<QString, sol::protected_function> m_handlers{};

private:
    void watch(int id, const QString &name, const Task &task);

    void reject(int id, const QString &name, const std::exception &error) const;
};

#endif //UNICOMM_UI_PAGE_H
