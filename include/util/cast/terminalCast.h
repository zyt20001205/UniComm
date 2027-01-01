#ifndef UNICOMM_TERMINALCAST_H
#define UNICOMM_TERMINALCAST_H

#include <QImage>
#include <QSinglePointEvent>
#include <ghostty/vt.h>

#include "util/cast/uniCastBase.h"

// color
template<>
[[nodiscard]] QColor uni_cast<QColor, GhosttyColorRgb>(const GhosttyColorRgb &from);

template<>
[[nodiscard]] GhosttyColorRgb uni_cast<GhosttyColorRgb, QColor>(const QColor &from);

// cursor
template<typename To>
[[nodiscard]] To uni_cast(const GhosttyRenderStateCursor &from, const QSize &cellSize);

template<>
[[nodiscard]] QRect uni_cast<QRect>(const GhosttyRenderStateCursor &from, const QSize &cellSize);

// formatter
template<typename To>
[[nodiscard]] To uni_cast(const GhosttySelection &from, GhosttyTerminal terminal);

template<>
[[nodiscard]] QString uni_cast<QString>(const GhosttySelection &from, GhosttyTerminal terminal);

// grid ref
template<typename To>
[[nodiscard]] To uni_cast(const QPointF &from, GhosttyTerminal terminal, const GhosttySizeReportSize &size);

template<>
[[nodiscard]] GhosttyGridRef uni_cast<GhosttyGridRef>(const QPointF &from, GhosttyTerminal terminal, const GhosttySizeReportSize &size);

// image
template<>
[[nodiscard]] QImage uni_cast<QImage, GhosttyKittyGraphicsImage>(const GhosttyKittyGraphicsImage &from);

struct TerminalImage {
    uint32_t id{};
    uint64_t generation{};
    int32_t z{};
    QRectF source;
    QRectF target;
    QImage image;
};

template<typename To>
[[nodiscard]] To uni_cast(const GhosttyRenderStateImageIterator &from, const QSize &cellSize);

template<>
[[nodiscard]] TerminalImage uni_cast<TerminalImage>(const GhosttyRenderStateImageIterator &from, const QSize &cellSize);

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

template<>
[[nodiscard]] QString uni_cast<QString, GhosttyRenderStateRowCells>(const GhosttyRenderStateRowCells &from);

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
[[nodiscard]] GhosttyMouseButton uni_cast<GhosttyMouseButton, Qt::MouseButtons>(const Qt::MouseButtons &from);

// selection gesture
struct TerminalSelectionEvent {
    GhosttySelectionGestureEventType type{};
    QPointF position;
    bool rectangle{};
    uint64_t timeNs{};
    uint64_t intervalNs{};
    double distance{};
};

template<typename To>
[[nodiscard]] To uni_cast(const TerminalSelectionEvent &from, GhosttyTerminal terminal, const GhosttySizeReportSize &size);

template<>
[[nodiscard]] GhosttySelectionGestureEvent uni_cast<GhosttySelectionGestureEvent>(const TerminalSelectionEvent &from, GhosttyTerminal terminal, const GhosttySizeReportSize &size);

#endif //UNICOMM_TERMINALCAST_H
