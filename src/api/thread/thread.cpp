#include "api/thread/thread.h"

#include <sol/error.hpp>

#include "globals.h"
#include "api/thread/closure.h"
#include "api/thread/task.h"
#include "core/globalManager.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"

Task Thread::start(const sol::object &fn, const sol::variadic_args &args, const QUrl &documentUrl, const RunMode::Value mode) {
    Closure closure(fn, args);
    QString threadId{};
    QFuture<QVariant> future{};
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, [&threadId, &future, threadpool, &documentUrl, mode, &closure] {
        const auto id = threadpool->threadStart(documentUrl, mode, &closure);
        auto *interpreter = threadpool->interpreterGet(id);
        if (!interpreter) return;
        threadId = id;
        future = interpreter->future();
    }, Qt::BlockingQueuedConnection);
    if (threadId.isEmpty()) throw sol::error("could not start thread");
    return Task(std::move(threadId), std::move(future));
}

void Thread::sleep(const int ms) {
    int elapsed = 0;
    while (elapsed < ms) {
        constexpr int INTERVAL = 100;
        if (QThread::currentThread()->isInterruptionRequested()) return;
        const int sleepTime = qMin(INTERVAL, ms - elapsed);
        QThread::msleep(sleepTime);
        elapsed += sleepTime;
    }
}
