#include "api/ui/qmlBridge.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWidget>

// public
UiQmlBridge::UiQmlBridge(QQuickWidget *widget, const QStringList &names)
    : QObject(widget) {
    auto *engine = widget->engine();
    const auto factory = engine->evaluate(QStringLiteral(R"JS(
        (bridge, names) => {
            const handlers = Object.create(null)
            const pending = new Map()
            let nextId = 0
            bridge.response.connect((id, value, error) => {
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
    const auto handlers = factory.call({engine->newQObject(this), engine->toScriptValue(names)});
    if (handlers.isError()) throw std::runtime_error(handlers.toString().toStdString());
    widget->rootContext()->setContextProperty("handlers", QVariant::fromValue(handlers));
}
