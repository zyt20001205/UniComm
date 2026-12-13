#ifndef UNICOMM_THREAD_TASK_H
#define UNICOMM_THREAD_TASK_H

#include <QFuture>
#include <QVariant>
#include <sol/forward.hpp>
#include <string>

class Task final {
public:
    Task(QString threadId, QFuture<QVariant> future);

    [[nodiscard]] std::string id() const;

    void stop() const;

    [[nodiscard]] bool done() const;

    [[nodiscard]] sol::object result(sol::this_state ts) const;

    [[nodiscard]] QFuture<QVariant> future() const;

private:
    QString m_threadId{};
    QFuture<QVariant> m_future{};
};

#endif //UNICOMM_THREAD_TASK_H
