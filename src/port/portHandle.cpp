#include "port/portHandle.h"

#include "globals.h"
#include "core/globalManager.h"
#include "port/portModule.h"
#include "port/module/ringBuffer.h"

// public
PortHandle::PortHandle(const std::string &name)
    : m_name(name) {
    auto *module = g_globalManager->portModuleGet();
    QMetaObject::invokeMethod(module, [&] {
        m_port = module->m_portHash.value(QString::fromStdString(name));
    }, Qt::BlockingQueuedConnection);
    if (!m_port) throw std::runtime_error(name + " does not exist");
}

PortType::Value PortHandle::type() const {
    return portGet()->type();
}

QJsonObject PortHandle::config() const {
    return dispatch(&BasePort::config);
}

QVariantHash PortHandle::info() const {
    return dispatch(&BasePort::info);
}

bool PortHandle::open() const {
    return dispatch(&BasePort::open);
}

void PortHandle::close() const {
    dispatch(&BasePort::close);
}

void PortHandle::clear() const {
    dispatch(&BasePort::clear);
}

bool PortHandle::write(const QByteArray &txData, const QString &logFormat) const {
    return dispatch([&](BasePort *port) { return port->write(txData, logFormat); });
}

QByteArray PortHandle::read(const int length, const int timeout, const QStringList &source) const {
    if (timeout < -1) return {};
    return read(length, QDeadlineTimer(timeout), source);
}

QByteArray PortHandle::read(const int length, const QDeadlineTimer &deadline, const QStringList &source) const {
    const auto buffer = bufferGet(source);
    return buffer ? buffer->read(length, deadline) : QByteArray{};
}

QByteArray PortHandle::peek(const int length, const int timeout, const QStringList &source) const {
    if (timeout < -1) return {};
    return peek(length, QDeadlineTimer(timeout), source);
}

QByteArray PortHandle::peek(const int length, const QDeadlineTimer &deadline, const QStringList &source) const {
    const auto buffer = bufferGet(source);
    return buffer ? buffer->peek(length, deadline) : QByteArray{};
}

QByteArray PortHandle::readUntil(const QByteArray &text, const int timeout, const QStringList &source) const {
    if (timeout < -1) return {};
    return readUntil(text, QDeadlineTimer(timeout), source);
}

QByteArray PortHandle::readUntil(const QByteArray &text, const QDeadlineTimer &deadline, const QStringList &source) const {
    const auto buffer = bufferGet(source);
    return buffer ? buffer->readUntil(text, deadline) : QByteArray{};
}

QByteArray PortHandle::peekUntil(const QByteArray &text, const int timeout, const QStringList &source) const {
    if (timeout < -1) return {};
    return peekUntil(text, QDeadlineTimer(timeout), source);
}

QByteArray PortHandle::peekUntil(const QByteArray &text, const QDeadlineTimer &deadline, const QStringList &source) const {
    const auto buffer = bufferGet(source);
    return buffer ? buffer->peekUntil(text, deadline) : QByteArray{};
}

// private
BasePort *PortHandle::portGet() const {
    auto *port = m_port.data();
    if (!port) throw std::runtime_error(m_name + ": port is no longer available");
    return port;
}

std::shared_ptr<RingBuffer> PortHandle::bufferGet(const QStringList &source) const {
    return dispatch([&](BasePort *port) { return port->bufferGet(source); });
}
