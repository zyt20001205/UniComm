#ifndef UNICOMM_BASEPORT_H
#define UNICOMM_BASEPORT_H

#include <QObject>
#include <QStringList>

#include "types/logTypes.h"
#include "types/portTypes.h"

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

    [[nodiscard]] virtual bool write(const QByteArray &txData, const QString &logFormat, const QString &txSuffix) {
        return false;
    }

    [[nodiscard]] virtual QByteArray read(int length, int timeout, const QString &logFormat, bool peek) {
        return {};
    }

    [[nodiscard]] virtual QByteArray readUntil(const QByteArray &text, int timeout, const QString &logFormat, bool peek) {
        return {};
    }

signals:
    void readyRead(const QStringList &source = {});

    void appendLog(LogType::Value type, const QString &prefix, const QString &message);

    void appendData(LogType::Value type, const QString &prefix, const QByteArray &data, const QString &format);

    void refreshPort(const QString &portName, bool active);

private:
    QThread *m_thread{};
};

#endif //UNICOMM_BASEPORT_H
