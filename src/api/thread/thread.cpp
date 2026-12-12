#include "api/thread/thread.h"

#include <sol/error.hpp>

#include "globals.h"
#include "api/thread/closure.h"
#include "api/thread/task.h"
#include "core/globalManager.h"
#include "runtime/luaInterpreter.h"
#include "runtime/threadpoolModule.h"

Task Thread::start(const sol::object &fn, const QUrl &documentUrl, const RunMode::Value mode) {
    Closure closure(fn);
    QString threadId{};
    QPointer<LuaInterpreter> interpreter{};
    QFuture<QCborValue> future{};
    auto *threadpool = g_globalManager->threadpoolModuleGet();
    QMetaObject::invokeMethod(threadpool, [&threadId, &interpreter, &future, threadpool, &documentUrl, mode, &closure] {
        const auto id = threadpool->threadStart(documentUrl, mode, &closure);
        interpreter = threadpool->interpreterGet(id);
        if (!interpreter) return;
        threadId = id;
        future = interpreter->future();
    }, Qt::BlockingQueuedConnection);
    if (threadId.isEmpty()) throw sol::error("could not start thread");
    return Task(std::move(threadId), std::move(interpreter), std::move(future));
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
