#include "api/ui/web.h"

#include <QFutureWatcher>
#include <QThread>
#include <sol/sol.hpp>
#include <vector>

#include "api/concurrent/closure.h"
#include "api/concurrent/task.h"
#include "api/ui/server.h"
#include "api/ui/ui.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "document/documentPage.h"
#include "document/module/webviewWidget.h"
#include "document/module/webWidget.h"
#include "globals.h"
#include "util/uniCast.h"

// public
UiWeb::UiWeb(const std::string &path, const sol::table &handlers, Ui *owner)
    : QObject(owner),
      m_source(uni_cast<QUrl>(LPath(QString::fromStdString(path)))) {
    for (const auto &[name, fn]: handlers) {
        if (name.get_type() != sol::type::string || fn.get_type() != sol::type::function) throw sol::error("ui expects named Lua handlers");
        m_handlers.insert(QString::fromStdString(name.as<std::string>()), fn.as<sol::main_protected_function>());
    }
    connect(this, &UiWeb::stdOut, owner, &Ui::stdOut);
    connect(this, &UiWeb::stdErr, owner, &Ui::stdErr);
    // release Lua references before the interpreter shuts down
    connect(owner, &Ui::exit, this, [this] { m_handlers.clear(); });
}

void UiWeb::open(const WebOptions &options) {
    auto *worker = QThread::currentThread();
    auto *owner = static_cast<Ui *>(parent());
    QString exception{"failed to open web page"};
    QMetaObject::invokeMethod(qApp, [this, worker, owner, names = m_handlers.keys(), options]() -> QString {
        if (worker->isInterruptionRequested()) return "terminated";

        UiServer *server;
        try {
            server = new UiServer(m_source, names, options);
            connect(server, &UiServer::request, this, &UiWeb::handleRequest);
            connect(this, &UiWeb::response, server, &UiServer::handleResponse);
            connect(this, &UiWeb::notification, server, &UiServer::handleNotification);
        } catch (const std::exception &error) {
            return QString::fromUtf8(error.what());
        }

        auto *page = g_globalManager->documentModuleGet()->documentOpen(server->url());
        auto *webview = qobject_cast<WebWidget *>(page->widgetGet())->handler();
        server->setParent(page);
        if (options.lan) emit stdOut("LAN: " + server->url().toEncoded() + '\n');
        connect(webview, &WebviewWidget::documentTitleChanged, page, [page](const QString &title) { page->setTitle(title); });
        connect(webview, &WebviewWidget::stdOut, this, &UiWeb::stdOut);
        connect(webview, &WebviewWidget::stdErr, this, &UiWeb::stdErr);
        connect(owner, &Ui::exit, page, &QWidget::close);
        connect(owner, &QObject::destroyed, page, &QWidget::close);
        connect(page, &QObject::destroyed, this, [this] { m_handlers.clear(); });
        connect(page, &QObject::destroyed, owner, &Ui::closed);
        m_page = page;
        return {};
    }, Qt::BlockingQueuedConnection, &exception);
    if (!exception.isEmpty()) throw sol::error(exception.toStdString());
    owner->opened();
}

void UiWeb::close() const {
    QMetaObject::invokeMethod(qApp, [this] { if (m_page) m_page->close(); }, Qt::BlockingQueuedConnection);
}

void UiWeb::notify(const std::string &name, const sol::variadic_args &args) const {
    QVariantList values;
    for (const sol::object &arg: args) values.append(arg.valid() ? uni_cast<QVariant>(arg) : QVariant::fromValue(nullptr));
    emit notification(QString::fromStdString(name), values);
}

// private
void UiWeb::handleRequest(const WebRequest &request, const QString &name, const QVariantList &args) {
    const auto it = m_handlers.constFind(name);
    if (it == m_handlers.cend()) {
        emit response(request, {}, "unknown handler: " + name);
        return;
    }
    try {
        const auto fn = it.value();
        std::vector<sol::object> values{};
        for (const auto &arg: args) values.push_back(uni_cast<sol::object>(fn.lua_state(), arg));
        const auto result = fn(sol::as_args(values));
        if (!result.valid()) throw result.get<sol::error>();
        if (result.return_count() > 1) throw sol::error("expected at most one return value");
        QVariant value;
        if (result.return_count() == 1) {
            const auto object = result.get<sol::object>();
            const auto type = object.get_type();
            if (type == sol::type::userdata && object.is<Task>()) {
                watch(request, name, object.as<const Task &>());
                return;
            }
            if (type != sol::type::nil) {
                if (type != sol::type::boolean && type != sol::type::number && type != sol::type::string && type != sol::type::table)
                    throw sol::error("expected a scalar, table or Task return value");
                value = uni_cast<QVariant>(object);
            }
        }
        emit response(request, value, {});
    } catch (const std::exception &error) {
        reject(request, name, error);
    }
}

void UiWeb::watch(const WebRequest &request, const QString &name, const Task &task) {
    auto *watcher = new QFutureWatcher<QVariant>(this);
    connect(watcher, &QFutureWatcher<QVariant>::finished, this, [this, watcher, request, name] {
        watcher->deleteLater();
        const auto it = m_handlers.constFind(name);
        if (it == m_handlers.cend()) return;
        try {
            const auto results = watcher->future().results();
            if (results.isEmpty()) throw sol::error("terminated");
            const auto &result = results.first();
            QVariant value;
            if (result.isValid()) value = uni_cast<QVariant>(Closure::restore(it.value().lua_state(), result));
            emit response(request, value, {});
        } catch (const std::exception &error) {
            reject(request, name, error);
        }
    });
    watcher->setFuture(task.future());
}

void UiWeb::reject(const WebRequest &request, const QString &name, const std::exception &error) const {
    const auto message = "ui [" + name.toUtf8() + "]: " + error.what();
    emit stdErr(message + '\n');
    emit response(request, {}, QString::fromUtf8(message));
}
