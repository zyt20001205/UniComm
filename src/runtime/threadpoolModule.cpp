#include "runtime/threadpoolModule.h"

#include <QDateTime>
#include <QEventLoop>
#include <QQuickWidget>
#include <QSharedPointer>
#include <QUuid>
#include <utility>

#include "globals.h"
#include "api/concurrent/task.h"
#include "core/globalManager.h"
#include "document/documentModule.h"
#include "debug/watchModule.h"
#include "mainWindow/statusModule.h"
#include "runtime/luaDebugger.h"
#include "runtime/luaInterpreter.h"
#include "terminal/terminalPage.h"

// public
ThreadpoolModule::ThreadpoolModule()
    : DockWidget("Threadpool"),
      m_widget(new QQuickWidget(g_globalManager->engineGet(), nullptr)) {
    setWidget(m_widget);
}

ThreadpoolModule::~ThreadpoolModule() {
    const auto timestamp = QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
    qDebug() << QString("[%1] %2 module destructed").arg(timestamp, uniqueName());
}

void ThreadpoolModule::frontendInit() {
    m_widget->setInitialProperties({{"threadpoolModule", QVariant::fromValue(this)}});
    m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_widget->setSource(QUrl("qrc:/qml/runtime/threadpoolModule.qml"));
}

void ThreadpoolModule::quit() {
    const auto total = m_threads.size();
    if (total == 0) return;
    QEventLoop loop{};
    connect(this, &ThreadpoolModule::finishThread, &loop, [this, total, &loop] {
        const auto current = total - m_threads.size();
        emit trackQuit(static_cast<float>(current) / static_cast<float>(total),
                       tr("Waiting for %1/%2 threads to terminate...").arg(current).arg(total));
        if (m_threads.isEmpty()) {
            emit trackQuit(0, "");
            loop.quit();
        }
    });
    emit trackQuit(0, tr("Waiting for 0/%1 threads to terminate...").arg(total));
    for (const auto &id: m_threads.keys()) threadStatusSet(id, ThreadStatus::Terminating);
    if (!m_threads.isEmpty()) loop.exec();
}

ThreadHandle ThreadpoolModule::threadStart(const RunMode::Value mode) {
    return threadLaunch(mode, std::nullopt);
}

ThreadHandle ThreadpoolModule::threadStart(const RunMode::Value mode, const QUrl &documentUrl) {
    if (g_terminating) return {};
    const auto script = g_globalManager->documentModuleGet()->textGet(documentUrl);
    return threadLaunch(mode, Job{.entry = script}, documentUrl);
}

ThreadHandle ThreadpoolModule::threadStart(const RunMode::Value mode, const QString &script) {
    return threadLaunch(mode, Job{.entry = script});
}

ThreadHandle ThreadpoolModule::threadStart(const RunMode::Value mode, Closure &&closure) {
    return threadLaunch(mode, Job{.entry = std::move(closure)});
}

void ThreadpoolModule::threadStatusSet(const QString &threadId, const ThreadStatus::Value status) {
    const auto entry = m_threads.find(threadId);
    if (entry == m_threads.end()) return;
    auto &thread = get<QVariantHash>(entry.value());
    if (thread.value("status").value<ThreadStatus::Value>() == ThreadStatus::Terminating) return;
    thread.insert("status", QVariant::fromValue(status));
    emit threadsChanged();
    if (status != ThreadStatus::Terminating) return;
    if (auto *interpreter = interpreterGet(threadId)) {
        if (!g_terminating) {
            auto *statusModule = g_globalManager->statusModuleGet();
            const int taskId = statusModule->backgroundAppend({
                .message = tr("Terminating %1...").arg(threadId.left(8))
            });
            connect(interpreter->thread(), &QThread::finished, statusModule, [statusModule, taskId] { statusModule->backgroundRemove(taskId); });
        }
        interpreter->stop();
    }
}

LuaInterpreter *ThreadpoolModule::interpreterGet(const QString &threadId) const {
    return m_threads.value(threadId).toHash().value("interpreter").value<QPointer<LuaInterpreter> >().data();
}

void ThreadpoolModule::inputWrite(const QString &threadId, const QByteArray &data) const {
    if (const auto *interpreter = interpreterGet(threadId)) interpreter->inputWrite(data);
}

void ThreadpoolModule::interpreterStateSet(const QString &threadId, const InterpreterState::Value state, const QUrl &cursorUrl, const int cursorLine) const {
    if (auto *debugger = debuggerGet(threadId)) debugger->stateSet(state, cursorUrl, cursorLine);
}

void ThreadpoolModule::watchExpressionsSet(const QHash<QUrl, QVariantHash> &expressions) const {
    for (const auto &threadId: m_threads.keys()) {
        if (auto *debugger = debuggerGet(threadId)) debugger->watchExpressionsSet(expressions);
    }
}

void ThreadpoolModule::watchValuesGet(const QString &threadId) const {
    if (auto *debugger = debuggerGet(threadId)) debugger->watchValuesRefresh();
}

void ThreadpoolModule::watchValueSet(const QString &threadId, const QString &expression, const QString &value, const LuaType::Value type) const {
    if (auto *debugger = debuggerGet(threadId)) debugger->watchValueSet(expression, value, type);
}

// private
LuaDebugger *ThreadpoolModule::debuggerGet(const QString &threadId) const {
    const auto *interpreter = interpreterGet(threadId);
    return interpreter ? interpreter->debuggerGet() : nullptr;
}

ThreadHandle ThreadpoolModule::threadLaunch(const RunMode::Value mode, std::optional<Job> job, const QUrl &documentUrl) {
    if (g_terminating) return {};
    const bool mainScript = job && std::holds_alternative<QString>(job->entry);
    auto name = documentUrl.fileName();
    if (!job.has_value()) name = "Thread.start";
    else if (std::holds_alternative<Closure>(job.value().entry)) name = "Task.run";
    else if (name.isEmpty()) name = "Script";
    auto *worker = new QThread(); // NOLINT
    const auto threadId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    ThreadHandle handle{.id = threadId};
    if (job.has_value()) {
        job.value().promise.start();
        handle.future = job.value().promise.future();
    }
    worker->setObjectName(threadId);
    auto output = QSharedPointer<QJsonObject>::create();
    // preload thread with lua session
    QVariantMap luaSession{};
    luaSession.insert("mode", QVariant::fromValue(mode));
    luaSession.insert("workspaceUrl", g_workspaceUrl);
    if (!documentUrl.isEmpty()) luaSession.insert("documentUrl", documentUrl);
    auto *interpreter = new LuaInterpreter(luaSession, !job.has_value()); // NOLINT
    interpreter->moveToThread(worker);

    if (auto *debugger = interpreter->debuggerGet()) {
        auto *watch = g_globalManager->watchModuleGet();
        debugger->watchExpressionsSet(watch->watchExpressionsGet());
        connect(debugger, &LuaDebugger::setCallStack, this, &ThreadpoolModule::setCallStack);
        connect(debugger, &LuaDebugger::setWatchValues, watch, &WatchModule::watchValuesSet);
    }
    connect(interpreter, &LuaInterpreter::writeTerminal, this, &ThreadpoolModule::writeTerminal);
    connect(worker, &QThread::started, [this, threadId, worker, output, interpreter, job = std::move(job)]() mutable {
        *output = interpreter->start(job);
        QMetaObject::invokeMethod(this, [this, threadId, worker] {
            get<QVariantHash>(m_threads[threadId]).remove("interpreter");
            emit threadsChanged();
            worker->quit();
        }, Qt::QueuedConnection);
    });
    connect(worker, &QThread::finished, interpreter, &LuaInterpreter::deleteLater);

    m_threads.insert(
        threadId,
        QVariantHash{
            {"mode", QVariant::fromValue(mode)},
            {"status", QVariant::fromValue(ThreadStatus::Running)},
            {"name", name},
            {"createdAt", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")},
            {"interpreter", QVariant::fromValue(QPointer(interpreter))}
        });
    emit threadsChanged();
    if (mainScript) emit recycleTerminal();
    if (auto *page = emit openTerminal(threadId, TerminalBackend::Lua, !mainScript)) {
        connect(page, &TerminalPage::terminateThread, this, [this, threadId] { threadStatusSet(threadId, ThreadStatus::Terminating); });
        connect(worker, &QThread::finished, page, &TerminalPage::threadFinished);
    }
    connect(worker, &QThread::finished, this, [this, threadId, worker, output] {
        m_threads.remove(threadId);
        emit threadsChanged();
        emit finishThread(threadId, *output);
        worker->deleteLater();
    });
    worker->start();
    return handle;
}
