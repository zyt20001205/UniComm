#ifndef UNICOMM_THREADPOOL_H
#define UNICOMM_THREADPOOL_H

#include <kddockwidgets/qtwidgets/views/DockWidget.h>
#include <QFuture>
#include <QJsonObject>
#include <QUrl>
#include <QVariantHash>
#include <QtQmlIntegration/qqmlintegration.h>
#include <optional>

#include "types/runtimeTypes.h"
#include "types/terminalTypes.h"

class QQuickWidget;

class Closure;
struct Job;
class LuaDebugger;
class LuaInterpreter;
class TerminalPage;

struct ThreadHandle {
    Q_GADGET
    QML_ANONYMOUS

public:
    QString id{};
    QFuture<QVariant> future{};
};

class ThreadpoolModule : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ThreadpoolModule is created by C++.")
    Q_MOC_INCLUDE("terminal/terminalPage.h")
    Q_PROPERTY(QVariantHash threads READ threadsGet NOTIFY threadsChanged)

public:
    explicit ThreadpoolModule();

    ~ThreadpoolModule() override;

    void frontendInit();

    [[nodiscard]] QVariantHash threadsGet() const { return m_threads; }

    void quit();

    [[nodiscard]] ThreadHandle threadStart(RunMode::Value mode);

    Q_INVOKABLE ThreadHandle threadStart(RunMode::Value mode, const QUrl &documentUrl);

    [[nodiscard]] ThreadHandle threadStart(RunMode::Value mode, const QString &script);

    [[nodiscard]] ThreadHandle threadStart(RunMode::Value mode, Closure &&closure);

    Q_INVOKABLE void threadStatusSet(const QString &threadId, ThreadStatus::Value status);

    [[nodiscard]] LuaInterpreter *interpreterGet(const QString &threadId) const;

    void inputWrite(const QString &threadId, const QByteArray &data) const;

    Q_INVOKABLE void interpreterStateSet(const QString &threadId, InterpreterState::Value state, const QUrl &cursorUrl = {}, int cursorLine = -1) const;

    void watchExpressionsSet(const QHash<QUrl, QVariantHash> &expressions) const;

    Q_INVOKABLE void watchValuesGet(const QString &threadId) const;

    Q_INVOKABLE void watchValueSet(const QString &threadId, const QString &expression, const QString &value, LuaType::Value type) const;

signals:
    void threadsChanged();

    TerminalPage *openTerminal(const QString &id, TerminalBackend::Value backend, bool preserveCurrentTab);

    void recycleTerminal();

    void closeTerminal(const QString &id);

    void writeTerminal(const QString &id, const QByteArray &data);

    void finishThread(const QString &threadId, const QJsonObject &output);

    void trackQuit(float secondaryProgress, const QString &secondaryLog) const;

    void setCallStack(const QString &threadId, const QVariantList &frames);

private:
    [[nodiscard]] LuaDebugger *debuggerGet(const QString &threadId) const;

    [[nodiscard]] ThreadHandle threadLaunch(RunMode::Value mode, std::optional<Job> job, const QUrl &documentUrl = {});

    QQuickWidget *m_widget{};
    QVariantHash m_threads{};
};

#endif //UNICOMM_THREADPOOL_H
