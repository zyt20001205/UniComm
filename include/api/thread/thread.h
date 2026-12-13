#ifndef UNICOMM_THREAD_H
#define UNICOMM_THREAD_H

#include <sol/forward.hpp>

#include "types/runtimeTypes.h"

class QUrl;
class Task;

class Thread final {
public:
    [[nodiscard]] static Task start(const sol::object &fn, const sol::variadic_args &args, const QUrl &documentUrl, RunMode::Value mode);

    static void sleep(int ms);
};

#endif //UNICOMM_THREAD_H
