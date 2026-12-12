#ifndef UNICOMM_THREAD_TASK_H
#define UNICOMM_THREAD_TASK_H

#include <QCborValue>
#include <QFuture>
#include <QPointer>
#include <sol/forward.hpp>
#include <string>

class LuaInterpreter;

class Task final {
public:
    Task(QString threadId, QPointer<LuaInterpreter> interpreter, QFuture<QCborValue> future);

    [[nodiscard]] std::string id() const;

    void stop() const;

    [[nodiscard]] bool done() const;

    [[nodiscard]] sol::object result(sol::this_state ts) const;

    [[nodiscard]] QFuture<QCborValue> future() const;

private:
    QString m_threadId{};
    QPointer<LuaInterpreter> m_interpreter{};
    QFuture<QCborValue> m_future{};
};

#endif //UNICOMM_THREAD_TASK_H
