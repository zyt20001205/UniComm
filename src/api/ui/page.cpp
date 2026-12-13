#include "api/ui/page.h"

#include <QFutureWatcher>
#include <QThread>
#include <sol/sol.hpp>

#include "api/concurrent/closure.h"
#include "api/concurrent/task.h"
#include "api/ui/ui.h"
#include "util/uniCast.h"

// public
UiPage::UiPage(const std::optional<std::string> &title, const std::string &path, const sol::table &handlers, Ui *owner)
    : QObject(owner),
      m_title(title.has_value() ? QString::fromStdString(title.value()) : owner->thread()->objectName().left(8)),
      m_source(uni_cast<QUrl>(LPath(QString::fromStdString(path)))) {
    for (const auto &[name, fn]: handlers) {
        if (name.get_type() != sol::type::string || fn.get_type() != sol::type::function) throw sol::error("ui.qml expects named Lua handlers");
        m_handlers.insert(QString::fromStdString(name.as<std::string>()), fn.as<sol::protected_function>());
    }
    // release Lua references before the interpreter shuts down
    connect(owner, &Ui::exit, this, [this] { m_handlers.clear(); });
}

// protected
void UiPage::request(const int id, const QString &name, const QVariantList &args) {
    const auto it = m_handlers.constFind(name);
    if (it == m_handlers.cend()) return;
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
                watch(id, name, object.as<const Task &>());
                return;
            }
            if (type != sol::type::nil) {
                if (type != sol::type::boolean && type != sol::type::number && type != sol::type::string && type != sol::type::table)
                    throw sol::error("expected a scalar, table or Task return value");
                value = uni_cast<QVariant>(object);
            }
        }
        emit reply(id, value, {});
    } catch (const std::exception &error) {
        reject(id, name, error);
    }
}

// private
void UiPage::watch(const int id, const QString &name, const Task &task) {
    auto *watcher = new QFutureWatcher<QVariant>(this);
    connect(watcher, &QFutureWatcher<QVariant>::finished, this, [this, watcher, id, name] {
        watcher->deleteLater();
        const auto it = m_handlers.constFind(name);
        if (it == m_handlers.cend()) return;
        try {
            const auto results = watcher->future().results();
            if (results.isEmpty()) throw sol::error("terminated");
            const auto &result = results.first();
            QVariant value;
            if (result.isValid()) value = uni_cast<QVariant>(Closure::restore(it.value().lua_state(), result));
            emit reply(id, value, {});
        } catch (const std::exception &error) {
            reject(id, name, error);
        }
    });
    watcher->setFuture(task.future());
}

void UiPage::reject(const int id, const QString &name, const std::exception &error) const {
    const auto *owner = static_cast<Ui *>(parent());
    const auto message = "ui.qml [" + name.toUtf8() + "]: " + error.what();
    emit owner->callbackError(message + '\n');
    emit reply(id, {}, QString::fromUtf8(message));
}
