#ifndef UNICOMM_THREAD_TASK_H
#define UNICOMM_THREAD_TASK_H

#include <QCborValue>
#include <QFuture>
#include <sol/forward.hpp>
#include <string>

class Task final {
public:
    Task(QString threadId, QFuture<QCborValue> future);

    [[nodiscard]] std::string id() const;

    void stop() const;

    [[nodiscard]] bool done() const;

    [[nodiscard]] sol::object result(sol::this_state ts) const;

    [[nodiscard]] QFuture<QCborValue> future() const;

private:
    QString m_threadId{};
    QFuture<QCborValue> m_future{};
};

#endif //UNICOMM_THREAD_TASK_H
