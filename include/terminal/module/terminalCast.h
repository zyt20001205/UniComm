#ifndef UNICOMM_TERMINALCAST_H
#define UNICOMM_TERMINALCAST_H

#include <QColor>
#include <vterm.h>

#include "util/uniCastBase.h"

template<typename D, typename S>
[[nodiscard]] D uni_cast(const VTermScreen *vts, const S &s, int depth = 0);

// vterm -> qt
struct TerminalCell;

template<>
[[nodiscard]] QColor uni_cast<QColor, VTermColor>(const VTermScreen *vts, const VTermColor &s, int depth);

template<>
[[nodiscard]] TerminalCell uni_cast<TerminalCell, VTermScreenCell>(const VTermScreen *vts, const VTermScreenCell &s, int depth);

// qt-> vterm
struct VTermButton {
    int value;

    VTermButton(int s) : value(s) {
    }

    operator int() const { return value; }
};

template<>
[[nodiscard]] VTermColor uni_cast<VTermColor, QColor>(const QColor &s, int depth);

template<>
[[nodiscard]] VTermButton uni_cast<VTermButton, int>(const int &s, int depth);

template<>
[[nodiscard]] VTermKey uni_cast<VTermKey, int>(const int &s, int depth);

template<>
[[nodiscard]] VTermModifier uni_cast<VTermModifier, int>(const int &s, int depth);

#endif //UNICOMM_TERMINALCAST_H
