#ifndef UNICOMM_CONCURRENT_THREAD_H
#define UNICOMM_CONCURRENT_THREAD_H

#include <QString>
#include <string>

#include "api/concurrent/task.h"
#include "types/runtimeTypes.h"

class LuaInterpreter;

class Thread final {
public:
    static void bind(LuaInterpreter *interpreter);

    static void sleep(int ms);

    [[nodiscard]] static Thread start(RunMode::Value mode);

    [[nodiscard]] std::string id() const;

    [[nodiscard]] Task invoke(const sol::object &fn, const sol::variadic_args &args) const;

    void stop() const;

private:
    QString m_threadId{};

    explicit Thread(QString threadId);
};

#endif //UNICOMM_CONCURRENT_THREAD_H
