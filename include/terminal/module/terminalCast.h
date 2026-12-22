#ifndef UNICOMM_TERMINALCAST_H
#define UNICOMM_TERMINALCAST_H

#include <QColor>
#include <ghostty/vt.h>

#include "util/uniCastBase.h"

template<>
[[nodiscard]] QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &s, int depth);

template<>
[[nodiscard]] GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &s, int depth);

template<>
[[nodiscard]] QString uni_cast<QString, GhosttyString>(const GhosttyString &s, int depth);

template<>
[[nodiscard]] GhosttyString uni_cast<GhosttyString, QByteArray>(const QByteArray &s, int depth);

template<>
[[nodiscard]] GhosttyMods uni_cast<GhosttyMods, Qt::KeyboardModifiers>(const Qt::KeyboardModifiers &s, int depth);

template<>
[[nodiscard]] GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButton>(const Qt::MouseButton &s, int depth);

template<>
[[nodiscard]] GhosttyKey uni_cast<GhosttyKey, int>(const int &s, int depth);

#endif //UNICOMM_TERMINALCAST_H
