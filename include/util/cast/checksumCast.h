#ifndef UNICOMM_CHECKSUMCAST_H
#define UNICOMM_CHECKSUMCAST_H

#include <QByteArray>
#include <utility>

#include "util/cast/uniCastBase.h"

struct ModbusCRC {
    QByteArray value;

    ModbusCRC(QByteArray from) : value(std::move(from)) {
    }

    operator QByteArray() const { return value; }
};

template<>
[[nodiscard]] ModbusCRC uni_cast<ModbusCRC, QByteArray>(const QByteArray &from);

struct ModbusLRC {
    QByteArray value;

    ModbusLRC(QByteArray from) : value(std::move(from)) {
    }

    operator QByteArray() const { return value; }
};

template<>
[[nodiscard]] ModbusLRC uni_cast<ModbusLRC, QByteArray>(const QByteArray &from);

#endif //UNICOMM_CHECKSUMCAST_H
