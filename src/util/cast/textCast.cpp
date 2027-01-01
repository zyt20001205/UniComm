#include "util/cast/textCast.h"

#include <QStringView>

template<>
QRawText uni_cast<QRawText, QByteArray>(const QByteArray &from) {
    static constexpr char16_t hex[] = u"0123456789abcdef";
    QString result(from.size() * 4, Qt::Uninitialized);
    auto *out = result.data();
    for (const quint8 byte: from) {
        *out++ = u'\\';
        *out++ = u'x';
        *out++ = hex[byte >> 4];
        *out++ = hex[byte & 0x0F];
    }
    return result;
}

template<>
QHexText uni_cast<QHexText, QByteArray>(const QByteArray &from) {
    return QString::fromLatin1(from.toHex(' ').toUpper());
}

template<>
QCtrlText uni_cast<QCtrlText, QString>(const QString &from) {
    static constexpr QStringView controls[] = {
        u"[NUL]", u"[SOH]", u"[STX]", u"[ETX]", u"[EOT]", u"[ENQ]", u"[ACK]", u"[BEL]",
        u"[BS]", u"[HT]", u"[LF]", u"[VT]", u"[FF]", u"[CR]", u"[SO]", u"[SI]",
        u"[DLE]", u"[DC1]", u"[DC2]", u"[DC3]", u"[DC4]", u"[NAK]", u"[SYN]", u"[ETB]",
        u"[CAN]", u"[EM]", u"[SUB]", u"[ESC]", u"[FS]", u"[GS]", u"[RS]", u"[US]"
    };
    QString result;
    result.reserve(from.size());
    for (const QChar ch: from) {
        const auto code = ch.unicode();
        if (code < 0x20) result += controls[code];
        else if (code == 0x7F) result += u"[DEL]";
        else result += ch;
    }
    return result;
}
