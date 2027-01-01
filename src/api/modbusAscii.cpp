#include "api/modbusAscii.h"

#include <sol/error.hpp>
#include <sol/state_view.hpp>

#include "runtime/luaInterpreter.h"
#include "util/cast/checksumCast.h"

// public
void ModbusAscii::bind(LuaInterpreter *interpreter) {
    auto &lua = interpreter->luaGet();
    lua.new_usertype<ModbusAscii>(
        "ModbusAscii",
        sol::no_constructor,
        sol::meta_function::garbage_collect, [](ModbusAscii *) {
        },
        "readCoils", &ModbusAscii::readCoils,
        "readDiscreteInputs", &ModbusAscii::readDiscreteInputs,
        "readHoldingRegisters", &ModbusAscii::readHoldingRegisters,
        "readInputRegisters", &ModbusAscii::readInputRegisters,
        "writeSingleCoil", &ModbusAscii::writeSingleCoil,
        "writeSingleRegister", &ModbusAscii::writeSingleRegister,
        "writeMultipleCoils", &ModbusAscii::writeMultipleCoils,
        "writeMultipleRegisters", &ModbusAscii::writeMultipleRegisters
    );
    auto modbusAscii = lua.create_table();
    modbusAscii.set_function("new", [interpreter](const std::string &portName, const int slaveAddr, const std::optional<int> timeout) {
        auto *obj = new ModbusAscii(interpreter);
        obj->init(portName, slaveAddr, timeout);
        return obj;
    });
    lua["ModbusAscii"] = modbusAscii;
}

ModbusAscii::ModbusAscii(QObject *parent)
    : QObject(parent) {
}

void ModbusAscii::init(const std::string &portName, const int slaveAddr, const std::optional<int> timeout) {
    m_port = PortHandle(portName);
    m_slaveAddr = slaveAddr;
    m_timeout = timeout.value_or(1000);

    const auto transaction = m_port.transaction();
    if (!m_port.open()) throw sol::error(m_port.name() + ": open failed");
}

sol::table ModbusAscii::readCoils(const sol::this_state ts, const int startAddr, const int quantity) const {
    return readBits(ts, FuncCode::ReadCoils, startAddr, quantity);
}

sol::table ModbusAscii::readDiscreteInputs(const sol::this_state ts, const int startAddr, const int quantity) const {
    return readBits(ts, FuncCode::ReadDiscreteInputs, startAddr, quantity);
}

std::string ModbusAscii::readHoldingRegisters(const int startAddr, const int quantity) const {
    return readRegisters(FuncCode::ReadHoldingRegisters, startAddr, quantity);
}

std::string ModbusAscii::readInputRegisters(const int startAddr, const int quantity) const {
    return readRegisters(FuncCode::ReadInputRegisters, startAddr, quantity);
}

void ModbusAscii::writeSingleCoil(const int coilAddr, const bool value) const {
    const QByteArray coilValue = value ? QByteArray::fromHex("FF00") : QByteArray::fromHex("0000");
    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(FuncCode::WriteSingleCoil, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(coilAddr, 16).rightJustified(4, '0').toUpper();
    txData += coilValue.toHex().toUpper();

    const auto result = request(FuncCode::WriteSingleCoil, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != 4)
        throw sol::error(m_port.name() + ": invalid modbus ascii write single coil response");
    if ((static_cast<quint8>(result.data.at(0)) << 8 | static_cast<quint8>(result.data.at(1))) != coilAddr)
        throw sol::error(m_port.name() + ": modbus ascii write single coil coil address inconsistent");
    if (result.data.sliced(2) != coilValue)
        throw sol::error(m_port.name() + ": modbus ascii write single coil coil value inconsistent");
}

void ModbusAscii::writeSingleRegister(const int regAddr, const std::string &data) const {
    const auto value = QByteArray::fromHex(QByteArray::fromStdString(data));
    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(FuncCode::WriteSingleRegister, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(regAddr, 16).rightJustified(4, '0').toUpper();
    txData += value.toHex().toUpper();

    const auto result = request(FuncCode::WriteSingleRegister, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != 4)
        throw sol::error(m_port.name() + ": invalid modbus ascii write single register response");
    if ((static_cast<quint8>(result.data.at(0)) << 8 | static_cast<quint8>(result.data.at(1))) != regAddr)
        throw sol::error(m_port.name() + ": modbus ascii write single register register address inconsistent");
    if (result.data.sliced(2) != value)
        throw sol::error(m_port.name() + ": modbus ascii write single register register value inconsistent");
}

void ModbusAscii::writeMultipleCoils(const int startAddr, const sol::table &values) const {
    const int quantity = static_cast<int>(values.size());
    const int byteCount = (quantity + 7) / 8;
    QByteArray coilData(byteCount, '\0');
    for (int i = 0; i < quantity; ++i) {
        if (values.get<bool>(i + 1))
            coilData[i / 8] = static_cast<char>(static_cast<quint8>(coilData.at(i / 8)) | 1U << (i % 8));
    }

    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(FuncCode::WriteMultipleCoils, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(startAddr, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(quantity, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(byteCount, 16).rightJustified(2, '0').toUpper();
    txData += coilData.toHex().toUpper();

    const auto result = request(FuncCode::WriteMultipleCoils, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != 4)
        throw sol::error(m_port.name() + ": invalid modbus ascii write multiple coils response");
    if ((static_cast<quint8>(result.data.at(0)) << 8 | static_cast<quint8>(result.data.at(1))) != startAddr)
        throw sol::error(m_port.name() + ": modbus ascii write multiple coils start address inconsistent");
    if ((static_cast<quint8>(result.data.at(2)) << 8 | static_cast<quint8>(result.data.at(3))) != quantity)
        throw sol::error(m_port.name() + ": modbus ascii write multiple coils quantity inconsistent");
}

void ModbusAscii::writeMultipleRegisters(const int startAddr, const std::string &data) const {
    const auto value = QByteArray::fromHex(QByteArray::fromStdString(data));
    const int regCount = static_cast<int>(value.size()) / 2;
    const int byteCount = static_cast<int>(value.size());
    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(FuncCode::WriteMultipleRegisters, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(startAddr, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(regCount, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(byteCount, 16).rightJustified(2, '0').toUpper();
    txData += value.toHex().toUpper();

    const auto result = request(FuncCode::WriteMultipleRegisters, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != 4)
        throw sol::error(m_port.name() + ": invalid modbus ascii write multiple registers response");
    if ((static_cast<quint8>(result.data.at(0)) << 8 | static_cast<quint8>(result.data.at(1))) != startAddr)
        throw sol::error(m_port.name() + ": modbus ascii write multiple registers start address inconsistent");
    if ((static_cast<quint8>(result.data.at(2)) << 8 | static_cast<quint8>(result.data.at(3))) != regCount)
        throw sol::error(m_port.name() + ": modbus ascii write multiple registers register count inconsistent");
}

// private
sol::table ModbusAscii::readBits(const sol::this_state ts, const int funcCode, const int startAddr, const int quantity) const {
    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(funcCode, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(startAddr, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(quantity, 16).rightJustified(4, '0').toUpper();
    const int byteCount = (quantity + 7) / 8;

    const auto result = request(funcCode, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != byteCount + 1 || static_cast<quint8>(result.data.at(0)) != byteCount)
        throw sol::error(m_port.name() + ": modbus ascii read bits byte count inconsistent");

    const QByteArray bitData = result.data.sliced(1);
    sol::state_view lua(ts);
    auto values = lua.create_table(quantity, 0);
    for (int i = 0; i < quantity; ++i)
        values[i + 1] = (static_cast<quint8>(bitData.at(i / 8)) & 1U << (i % 8)) != 0;
    return values;
}

std::string ModbusAscii::readRegisters(const int funcCode, const int startAddr, const int quantity) const {
    QByteArray txData = ":";
    txData += QByteArray::number(m_slaveAddr, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(funcCode, 16).rightJustified(2, '0').toUpper();
    txData += QByteArray::number(startAddr, 16).rightJustified(4, '0').toUpper();
    txData += QByteArray::number(quantity, 16).rightJustified(4, '0').toUpper();
    const int byteCount = quantity * 2;

    const auto result = request(funcCode, txData);
    if (!result.exception.isEmpty()) throw sol::error(m_port.name() + ": " + result.exception.toStdString());

    if (result.data.size() != byteCount + 1 || static_cast<quint8>(result.data.at(0)) != byteCount)
        throw sol::error(m_port.name() + ": modbus ascii read registers byte count inconsistent");

    const QByteArray regData = result.data.sliced(1);
    return {regData.constData(), static_cast<std::string::size_type>(regData.size())};
}

ModbusAscii::Result ModbusAscii::request(const int funcCode, const QByteArray &txData) const {
    const auto frame = txData + uni_cast<ModbusLRC>(txData).value + "\r\n";
    const auto transaction = m_port.transaction();
    if (!m_port.write(frame, "ascii")) return {.exception = "write failed"};

    return parser(funcCode, m_port.readUntil("\r\n", m_timeout));
}

ModbusAscii::Result ModbusAscii::parser(const int funcCode, const QByteArray &rxData) const {
    if (rxData.isEmpty()) return {.data = {}, .exception = "read timeout"};
    if (rxData.size() < 11) return {.data = {}, .exception = "invalid modbus ascii response"};
    if (rxData.at(0) != ':') return {.data = {}, .exception = "modbus ascii colon missing"};
    if (rxData.sliced(rxData.size() - 4, 2) != uni_cast<ModbusLRC>(rxData.chopped(4)).value) return {.data = {}, .exception = "modbus ascii checksum error"};
    if (rxData.sliced(1, 2).toUInt(nullptr, 16) != m_slaveAddr) return {.data = {}, .exception = "modbus ascii slave address inconsistent"};

    const auto rxFuncCode = rxData.sliced(3, 2).toUInt(nullptr, 16);
    if (rxFuncCode == (funcCode | FuncCode::ExceptionMask))
        return {.data = {}, .exception = "modbus exception(" + QString::number(rxData.sliced(5, 2).toUInt(nullptr, 16)) + ")"};
    if (rxFuncCode != funcCode) return {.data = {}, .exception = "modbus ascii function code inconsistent"};

    return {.data = QByteArray::fromHex(rxData.sliced(5, rxData.size() - 9)), .exception = {}};
}
