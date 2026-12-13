#ifndef UNICOMM_LUADEBUGGER_H
#define UNICOMM_LUADEBUGGER_H

#include <QMutex>
#include <QObject>
#include <QSet>
#include <QUrl>
#include <QWaitCondition>
#include <sol/forward.hpp>

#include "types/runtimeTypes.h"

class IO;

class LuaDebugger final : public QObject {
    Q_OBJECT

public:
    explicit LuaDebugger(IO *io, QObject *parent = nullptr);

    void attach(lua_State *L);

    void wake();

    void stateSet(InterpreterState::Value state, const QUrl &cursorUrl, int cursorLine);

    void watchExpressionsSet(const QHash<QUrl, QVariantHash> &expressions);

    void watchValuesRefresh();

    void watchValueSet(const QString &expression, const QString &value, LuaType::Value type);

signals:
    void setCallStack(const QString &threadId, const QVariantList &frames);

    void setWatchValues(const QString &threadId, const QUrl &documentUrl, const QVariantHash &results);

private:
    struct WatchEdit {
        QString expression;
        QString value;
        LuaType::Value type;
    };

    static void hook(lua_State *L, lua_Debug *ar);

    void line(lua_State *L, lua_Debug *ar);

    [[nodiscard]] bool breakpointHit(lua_State *L, lua_Debug *ar, const QUrl &documentUrl, int line) const;

    void callStackSet(lua_State *L);

    [[nodiscard]] static QVariantHash watchValueGet(const sol::object &object, const QString &expression, const QSet<QString> &open,
                                                    WatchSource::Value source = WatchSource::Expression);

    [[nodiscard]] static QVariantHash watchValuesGet(lua_State *L, lua_Debug *ar, const QVariantHash &expressions);

    void watchValueApply(lua_State *L, lua_Debug *ar, const WatchEdit &edit) const;

    IO *m_io{};
    QMutex m_debugMutex{};
    QWaitCondition m_debugCondition{};
    InterpreterState::Value m_state{InterpreterState::Resume};
    int m_currentDepth{};
    int m_baseDepth{};
    QUrl m_cursorUrl{};
    int m_cursorLine{-1};
    QHash<QUrl, QVariantHash> m_expressions{};
    QList<WatchEdit> m_watchEdits{};
    bool m_watchValuesRefresh{};
};

#endif //UNICOMM_LUADEBUGGER_H
