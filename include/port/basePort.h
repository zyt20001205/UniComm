#ifndef UNICOMM_BASEPORT_H
#define UNICOMM_BASEPORT_H

#include <QMutex>
#include <QPointer>
#include <QScopeGuard>
#include <QThread>
#include <memory>
#include <stdexcept>

#include "types/logTypes.h"
#include "types/portTypes.h"

class RingBuffer;

class BasePort : public QObject {
    Q_OBJECT

public:
    explicit BasePort(QObject *parent = nullptr);

    ~BasePort() override = default;

    [[nodiscard]] virtual PortType::Value type() = 0;

    [[nodiscard]] virtual QJsonObject config() = 0;

    [[nodiscard]] virtual QVariantHash info() = 0;

    [[nodiscard]] virtual bool open() = 0;

    virtual void close() = 0;

    virtual void clear() = 0;

    [[nodiscard]] auto transaction() const {
        thread_local int depth{};
        const auto mutex = m_mutex;
        const QPointer port(this);
        const auto *thread = QThread::currentThread();
        // Never wait for another port while holding a transaction.
        if (depth > 0) {
            if (!mutex->tryLock()) throw std::runtime_error("port is busy");
        } else {
            while (!mutex->tryLock(50)) {
                if (thread->isInterruptionRequested()) throw std::runtime_error("terminated");
            }
        }

        ++depth;
        auto guard = qScopeGuard([mutex] {
            --depth;
            mutex->unlock();
        });
        if (!port) throw std::runtime_error("port is no longer available");
        if (thread->isInterruptionRequested()) throw std::runtime_error("terminated");
        return guard;
    }

    [[nodiscard]] virtual bool write(const QByteArray &txData, const QString &logFormat) {
        return false;
    }

    [[nodiscard]] QByteArray read(int length, int timeout, const QStringList &source = {});

    [[nodiscard]] QByteArray peek(int length, int timeout, const QStringList &source = {});

    [[nodiscard]] QByteArray readUntil(const QByteArray &text, int timeout, const QStringList &source = {});

    [[nodiscard]] QByteArray peekUntil(const QByteArray &text, int timeout, const QStringList &source = {});

signals:
    void readyRead(const QStringList &source = {});

    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

    void appendData(LogType::Value type, const QString &prefix, const QByteArray &data, const QString &format);

    void refreshPort(const QString &portName, bool active);

protected:
    [[nodiscard]] virtual std::shared_ptr<RingBuffer> bufferGet(const QStringList &) {
        return {};
    }

private:
    [[nodiscard]] std::shared_ptr<RingBuffer> _bufferGet(const QStringList &source);

    std::shared_ptr<QMutex> m_mutex{std::make_shared<QMutex>()};
    QThread *m_thread{};
};

#endif //UNICOMM_BASEPORT_H
