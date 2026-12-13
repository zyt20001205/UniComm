#ifndef UNICOMM_THREAD_TASK_H
#define UNICOMM_THREAD_TASK_H

#include <QFuture>
#include <QVariant>
#include <sol/forward.hpp>

class Thread;

class Task {
public:
    explicit Task(QFuture<QVariant> future);

    [[nodiscard]] bool done() const;

    [[nodiscard]] sol::object result(sol::this_state ts) const;

    [[nodiscard]] QFuture<QVariant> future() const;

private:
    QFuture<QVariant> m_future{};
};

// avoid reading sol2's runtime inheritance flag while another VM registers Thread
SOL_DERIVED_CLASSES(Task, Thread);

#endif //UNICOMM_THREAD_TASK_H
