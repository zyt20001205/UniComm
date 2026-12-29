#ifndef UNICOMM_UI_WEB_H
#define UNICOMM_UI_WEB_H

#include <QPointer>
#include <QUrl>
#include <QVariantList>
#include <sol/protected_function.hpp>
#include <sol/table.hpp>

#include <exception>
#include <string>

class DocumentPage;
class Task;
class Ui;
struct WebRequest;
Q_MOC_INCLUDE("api/ui/server.h")

struct WebOptions {
    bool lan{};
    quint16 port{};
};

class UiWeb final : public QObject {
    Q_OBJECT

public:
    UiWeb(const std::string &path, const sol::table &handlers, Ui *owner);

    void open(const WebOptions &options);

    void close() const;

signals:
    void response(const WebRequest &request, const QVariant &value, const QString &error) const;

    void stdOut(const QByteArray &data) const;

    void stdErr(const QByteArray &data) const;

private:
    void request(const WebRequest &request, const QString &name, const QVariantList &args);

    void watch(const WebRequest &request, const QString &name, const Task &task);

    void reject(const WebRequest &request, const QString &name, const std::exception &error) const;

    QUrl m_source{};
    QMap<QString, sol::main_protected_function> m_handlers{};
    QPointer<DocumentPage> m_page{};
};

#endif //UNICOMM_UI_WEB_H
