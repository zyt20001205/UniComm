#ifndef UNICOMM_THREAD_CLOSURE_H
#define UNICOMM_THREAD_CLOSURE_H

#include <QCborArray>
#include <sol/bytecode.hpp>
#include <sol/forward.hpp>
#include <string>

class Closure final {
public:
    explicit Closure(const sol::object &fn);

    [[nodiscard]] sol::protected_function_result call(sol::state_view &lua, const std::string &chunkName) const;

    [[nodiscard]] static QCborValue snapshot(const sol::object &value, const std::string &label, int depth = 0);

    [[nodiscard]] static sol::object restore(sol::state_view lua, const QCborValue &value);

private:
    static constexpr int MAX_DEPTH = 100;
    sol::bytecode m_bytecode{};
    QCborArray m_captures{};
    int m_envSlot = 0;
};

#endif //UNICOMM_THREAD_CLOSURE_H
