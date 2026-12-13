#ifndef UNICOMM_CONCURRENT_TASK_H
#define UNICOMM_CONCURRENT_TASK_H

#include <QFuture>
#include <QPromise>
#include <QVariant>
#include <sol/forward.hpp>
#include <variant>

#include "api/concurrent/closure.h"
#include "types/runtimeTypes.h"

class LuaInterpreter;

struct Job {
    std::variant<QString, Closure> entry;
    QPromise<QVariant> promise{};
};

class Task final {
public:
    static void bind(LuaInterpreter *interpreter);

    explicit Task(QFuture<QVariant> future);

    [[nodiscard]] static Task run(const sol::object &fn, const sol::variadic_args &args, RunMode::Value mode);

    [[nodiscard]] bool done() const;

    [[nodiscard]] sol::object result(sol::this_state ts) const;

    [[nodiscard]] QFuture<QVariant> future() const;

private:
    QFuture<QVariant> m_future{};
};

#endif //UNICOMM_CONCURRENT_TASK_H
