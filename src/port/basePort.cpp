#include "port/basePort.h"

#include <QThread>

#include "port/module/ringBuffer.h"

// public
BasePort::BasePort(QObject *parent)
    : QObject(parent),
      m_thread(new QThread()) {
    this->moveToThread(m_thread);
    connect(m_thread, &QThread::finished, this, &QObject::deleteLater);
    connect(m_thread, &QThread::finished, m_thread, &QThread::deleteLater);
    m_thread->start();
}

QByteArray BasePort::read(const int length, const int timeout, const QStringList &source) {
    const auto buffer = _bufferGet(source);
    return buffer ? buffer->read(length, timeout) : QByteArray{};
}

QByteArray BasePort::peek(const int length, const int timeout, const QStringList &source) {
    const auto buffer = _bufferGet(source);
    return buffer ? buffer->peek(length, timeout) : QByteArray{};
}

QByteArray BasePort::readUntil(const QByteArray &text, const int timeout, const QStringList &source) {
    const auto buffer = _bufferGet(source);
    return buffer ? buffer->readUntil(text, timeout) : QByteArray{};
}

QByteArray BasePort::peekUntil(const QByteArray &text, const int timeout, const QStringList &source) {
    const auto buffer = _bufferGet(source);
    return buffer ? buffer->peekUntil(text, timeout) : QByteArray{};
}

// private
std::shared_ptr<RingBuffer> BasePort::_bufferGet(const QStringList &source) {
    std::shared_ptr<RingBuffer> buffer;
    QMetaObject::invokeMethod(this, [this, &source] { return bufferGet(source); }, Qt::BlockingQueuedConnection, &buffer);
    return buffer;
}
