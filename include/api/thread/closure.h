#ifndef UNICOMM_THREAD_CLOSURE_H
#define UNICOMM_THREAD_CLOSURE_H

#include <QVariant>
#include <sol/bytecode.hpp>
#include <sol/forward.hpp>
#include <string>

class Closure final {
public:
    Closure(const sol::object &fn, const sol::variadic_args &args);

    [[nodiscard]] sol::protected_function_result call(sol::state_view &lua, const std::string &chunkName) const;

    [[nodiscard]] static QVariant snapshot(const sol::object &value, const std::string &label, int depth = 0);

    [[nodiscard]] static sol::object restore(sol::state_view lua, const QVariant &value);

private:
    using Table = QList<QPair<QVariant, QVariant>>;

    static constexpr int MAX_DEPTH = 100;
    sol::bytecode m_bytecode{};
    QVariantList m_captures{};
    QVariantList m_args{};

    Closure(const sol::object &fn, const std::string &label, int depth);

    [[nodiscard]] sol::protected_function load(sol::state_view lua, const std::string &chunkName) const;
};

#endif //UNICOMM_THREAD_CLOSURE_H
