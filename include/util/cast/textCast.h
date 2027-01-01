#ifndef UNICOMM_TEXTCAST_H
#define UNICOMM_TEXTCAST_H

#include <QByteArray>
#include <QString>
#include <utility>

#include "util/cast/uniCastBase.h"

struct QRawText {
    QString value;

    QRawText(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QRawText uni_cast<QRawText, QByteArray>(const QByteArray &from);

struct QHexText {
    QString value;

    QHexText(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QHexText uni_cast<QHexText, QByteArray>(const QByteArray &from);

struct QCtrlText {
    QString value;

    QCtrlText(QString from) : value(std::move(from)) {
    }

    operator QString() const { return value; }
};

template<>
[[nodiscard]] QCtrlText uni_cast<QCtrlText, QString>(const QString &from);

#endif //UNICOMM_TEXTCAST_H
