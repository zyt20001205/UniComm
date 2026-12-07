#include "api/ui/qml.h"

#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QThread>
#include <sol/sol.hpp>

#include "api/ui/ui.h"
#include "core/globalManager.h"
#include "globals.h"
#include "mainWindow/mainWindow.h"
#include "util/uniCast.h"

// public
UiQml::UiQml(const sol::optional<std::string> &title, const std::string &path, const sol::table &handlers, Ui *owner)
    : QObject(owner),
      m_title(title.has_value() ? QString::fromStdString(title.value()) : QString("0x%1").arg(reinterpret_cast<quintptr>(owner->thread()), 0, 16)),
      m_source(uni_cast<QUrl>(LPath(QString::fromStdString(path)))) {
    for (const auto &[name, fn]: handlers) {
        if (name.get_type() != sol::type::string || fn.get_type() != sol::type::function) throw sol::error("ui.qml expects named Lua handlers");
        m_handlers.insert(QString::fromStdString(name.as<std::string>()), fn.as<sol::protected_function>());
    }
    // release Lua references before the interpreter shuts down
    connect(owner, &Ui::exit, this, [this] { m_handlers.clear(); });
}

void UiQml::open() {
    auto *worker = QThread::currentThread();
    auto *owner = static_cast<Ui *>(parent());
    QString exception{"failed to open window"};
    QMetaObject::invokeMethod(qApp, [this, worker, owner, names = m_handlers.keys()]() -> QString {
        if (worker->isInterruptionRequested()) return "terminated";

        auto *window = new QQuickView();
        window->setTitle(m_title);
        window->setTransientParent(g_globalManager->mainWindowGet()->windowHandle());
        window->setResizeMode(QQuickView::SizeRootObjectToView);
        connect(owner, &Ui::exit, window, &QWindow::close);
        connect(owner, &QObject::destroyed, window, &QObject::deleteLater);
        connect(window, &QQuickWindow::closing, window, &QObject::deleteLater);

        try {
            auto *bridge = new UiQmlBridge(window);
            connect(bridge, &UiQmlBridge::request, this, &UiQml::invoke, Qt::QueuedConnection);
            connect(this, &UiQml::reply, bridge, &UiQmlBridge::reply, Qt::QueuedConnection);
            connect(window, &QObject::destroyed, this, [this] { m_handlers.clear(); }, Qt::QueuedConnection);

            auto *engine = window->engine();
            const auto factory = engine->evaluate(QStringLiteral(R"JS(
                (bridge, names) => {
                    const handlers = Object.create(null)
                    const pending = new Map()
                    let nextId = 0
                    bridge.reply.connect((id, value, error) => {
                        const call = pending.get(id)
                        pending.delete(id)
                        if (error) call.reject(new Error(error))
                        else call.resolve(value == null ? undefined : value)
                    })
                    for (const name of names) {
                        handlers[name] = (...args) => new Promise((resolve, reject) => {
                            if (args.some(arg => arg != null && !["boolean", "number", "string"].includes(typeof arg)))
                                throw new TypeError(name + " expects scalar arguments")
                            const id = ++nextId
                            pending.set(id, { resolve, reject })
                            bridge.request(id, name, args)
                        })
                    }
                    return handlers
                }
            )JS"));
            const auto handlers = factory.call({engine->newQObject(bridge), engine->toScriptValue(names)});
            if (handlers.isError()) throw std::runtime_error(handlers.toString().toStdString());
            window->rootContext()->setContextProperty("handlers", QVariant::fromValue(handlers));
            window->setSource(m_source);
            if (window->status() == QQuickView::Error) {
                const auto error = window->errors().first().toString();
                delete window;
                return error;
            }
            if (!window->rootObject()) throw std::runtime_error("QML page is not ready");
        } catch (const std::exception &error) {
            delete window;
            return QString::fromUtf8(error.what());
        }

        if (window->size().isEmpty()) window->resize(480, 320);
        m_window = window;
        connect(window, &QObject::destroyed, owner, &Ui::closed, Qt::QueuedConnection);
        window->show();
        return {};
    }, Qt::BlockingQueuedConnection, &exception);
    if (!exception.isEmpty()) throw sol::error(exception.toStdString());
    owner->opened();
}

void UiQml::close() const {
    QMetaObject::invokeMethod(qApp, [this] { if (m_window) m_window->close(); }, Qt::BlockingQueuedConnection);
}

void UiQml::set(const std::string &name, const sol::object &value) const {
    const auto type = value.get_type();
    if (type != sol::type::boolean && type != sol::type::number && type != sol::type::string) throw sol::error("page:set expects a boolean, number or string");
    const auto data = uni_cast<QVariant>(value);

    QString exception{};
    QMetaObject::invokeMethod(qApp, [this, &name, &data]() -> QString {
        if (!m_window || !m_window->isVisible()) return "QML window is closed";
        auto *root = m_window->rootObject();
        const auto *meta = root->metaObject();
        const int index = meta->indexOfProperty(name.c_str());
        if (index == -1) return "unknown QML property: " + QString::fromStdString(name);
        if (!meta->property(index).write(root, data)) return "cannot write QML property: " + QString::fromStdString(name);
        return {};
    }, Qt::BlockingQueuedConnection, &exception);
    if (!exception.isEmpty()) throw sol::error(exception.toStdString());
}

// private
void UiQml::invoke(const int id, const QString &name, const QVariantList &args) const {
    const auto it = m_handlers.constFind(name);
    if (it == m_handlers.cend()) return;
    const auto *owner = static_cast<Ui *>(parent());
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
            if (type != sol::type::nil) {
                if (type != sol::type::boolean && type != sol::type::number && type != sol::type::string && type != sol::type::table)
                    throw sol::error("expected a scalar or table return value");
                value = uni_cast<QVariant>(object);
            }
        }
        emit reply(id, value, {});
    } catch (const std::exception &error) {
        const auto message = "ui.qml [" + name.toUtf8() + "]: " + error.what();
        emit owner->callbackError(message + '\n');
        emit reply(id, {}, QString::fromUtf8(message));
    }
}
