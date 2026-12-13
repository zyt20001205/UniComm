#ifndef UNICOMM_THREAD_H
#define UNICOMM_THREAD_H

#include <string>

#include "api/thread/task.h"
#include "types/runtimeTypes.h"

class QUrl;

class Thread final : public Task {
public:
    [[nodiscard]] static Thread start(const sol::object &fn, const sol::variadic_args &args, const QUrl &documentUrl, RunMode::Value mode);

    static void sleep(int ms);

    [[nodiscard]] std::string id() const;

    void stop() const;

private:
    QString m_threadId{};

    Thread(QString threadId, QFuture<QVariant> future);
};

#endif //UNICOMM_THREAD_H
