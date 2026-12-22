#ifndef UNICOMM_TERMINALCAST_H
#define UNICOMM_TERMINALCAST_H

#include <QColor>
#include <QPointF>
#include <QSinglePointEvent>
#include <ghostty/vt.h>

#include "util/uniCastBase.h"

// color
template<>
[[nodiscard]] QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &from);

template<>
[[nodiscard]] GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &from);

// point
template<typename To>
[[nodiscard]] To uni_cast(const QPointF &from, const GhosttySizeReportSize &size);

template<>
[[nodiscard]] GhosttyPoint uni_cast<GhosttyPoint>(const QPointF &from, const GhosttySizeReportSize &size);

template<>
[[nodiscard]] GhosttySurfacePosition uni_cast<GhosttySurfacePosition, QPointF>(const QPointF &from);

// string
template<>
[[nodiscard]] QString uni_cast<QString, GhosttyString>(const GhosttyString &from);

template<>
[[nodiscard]] GhosttyString uni_cast<GhosttyString, QByteArray>(const QByteArray &from);

// key
template<typename To>
[[nodiscard]] To uni_cast(const QKeyEvent &from, QByteArray &text);

template<>
[[nodiscard]] GhosttyKeyEvent uni_cast<GhosttyKeyEvent>(const QKeyEvent &from, QByteArray &text);

template<>
[[nodiscard]] GhosttyKey uni_cast<GhosttyKey, int>(const int &from);

template<>
[[nodiscard]] GhosttyMods uni_cast<GhosttyMods, Qt::KeyboardModifiers>(const Qt::KeyboardModifiers &from);

// mouse
template<typename To>
[[nodiscard]] To uni_cast(const QSinglePointEvent &from, int wheelLines);

template<>
[[nodiscard]] GhosttyMouseEvent uni_cast<GhosttyMouseEvent>(const QSinglePointEvent &from, int wheelLines);

template<>
[[nodiscard]] GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButton>(const Qt::MouseButton &from);

#endif //UNICOMM_TERMINALCAST_H
