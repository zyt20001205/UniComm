#include "terminal/module/terminalCast.h"

#include <Qt>
#include <utility>

#include "terminal/module/terminalCoreTypes.h"

// vterm -> qt
template<>
QColor uni_cast<QColor, VTermColor>(const VTermScreen *vts, const VTermColor &s, const int depth) {
    Q_UNUSED(depth);
    VTermColor d = s;
    vterm_screen_convert_color_to_rgb(vts, &d);
    return {d.rgb.red, d.rgb.green, d.rgb.blue};
}

template<>
TerminalCell uni_cast<TerminalCell, VTermScreenCell>(const VTermScreen *vts, const VTermScreenCell &s, const int depth) {
    Q_UNUSED(depth);
    TerminalCell d{};
    d.width = static_cast<int>(s.width);

    if (s.chars[0] == UINT32_MAX) {
        d.text = QString{};
        d.width = 0;
    } else if (s.chars[0] == 0 || s.chars[0] == ' ') {
        d.text = ' ';
    } else {
        int length = 0;
        while (length < VTERM_MAX_CHARS_PER_CELL && s.chars[length] != 0 && s.chars[length] != UINT32_MAX) ++length;
        d.text = QString::fromUcs4(reinterpret_cast<const char32_t *>(s.chars), length);
    }

    d.bold = s.attrs.bold;
    d.underline = s.attrs.underline != VTERM_UNDERLINE_OFF;
    d.italic = s.attrs.italic;
    d.strike = s.attrs.strike;

    d.foreground = uni_cast<QColor>(vts, s.fg);
    d.background = uni_cast<QColor>(vts, s.bg);

    d.uri = s.uri;
    d.dim = s.attrs.dim;
    d.overline = s.attrs.overline;

    if (s.attrs.reverse) std::swap(d.foreground, d.background);
    if (d.dim) {
        d.foreground = QColor(
            (d.foreground.red() * 55 + d.background.red() * 45) / 100,
            (d.foreground.green() * 55 + d.background.green() * 45) / 100,
            (d.foreground.blue() * 55 + d.background.blue() * 45) / 100
        );
    }
    if (s.attrs.conceal) d.foreground = d.background;

    return d;
}

// qt-> vterm
template<>
VTermColor uni_cast<VTermColor, QColor>(const QColor &s, const int depth) {
    Q_UNUSED(depth);
    VTermColor d{};
    vterm_color_rgb(&d, s.red(), s.green(), s.blue());
    return d;
}

template<>
VTermButton uni_cast<VTermButton, int>(const int &s, const int depth) {
    Q_UNUSED(depth);
    switch (s) {
        case Qt::LeftButton:
            return 1;
        case Qt::MiddleButton:
            return 2;
        case Qt::RightButton:
            return 3;
        default:
            return 0;
    }
}

template<>
VTermKey uni_cast<VTermKey, int>(const int &s, const int depth) {
    Q_UNUSED(depth);
    int d = VTERM_KEY_NONE;
    switch (s) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            d = VTERM_KEY_ENTER;
            break;
        case Qt::Key_Tab:
        case Qt::Key_Backtab:
            d = VTERM_KEY_TAB;
            break;
        case Qt::Key_Backspace:
            d = VTERM_KEY_BACKSPACE;
            break;
        case Qt::Key_Escape:
            d = VTERM_KEY_ESCAPE;
            break;
        case Qt::Key_Up:
            d = VTERM_KEY_UP;
            break;
        case Qt::Key_Down:
            d = VTERM_KEY_DOWN;
            break;
        case Qt::Key_Left:
            d = VTERM_KEY_LEFT;
            break;
        case Qt::Key_Right:
            d = VTERM_KEY_RIGHT;
            break;
        case Qt::Key_Insert:
            d = VTERM_KEY_INS;
            break;
        case Qt::Key_Delete:
            d = VTERM_KEY_DEL;
            break;
        case Qt::Key_Home:
            d = VTERM_KEY_HOME;
            break;
        case Qt::Key_End:
            d = VTERM_KEY_END;
            break;
        case Qt::Key_PageUp:
            d = VTERM_KEY_PAGEUP;
            break;
        case Qt::Key_PageDown:
            d = VTERM_KEY_PAGEDOWN;
            break;
        default:
            if (s >= Qt::Key_F1 && s <= Qt::Key_F35) {
                d = VTERM_KEY_FUNCTION(s - Qt::Key_F1 + 1);
            }
            break;
    }
    return static_cast<VTermKey>(d);
}

template<>
VTermModifier uni_cast<VTermModifier, int>(const int &s, const int depth) {
    Q_UNUSED(depth);
    int d = VTERM_MOD_NONE;
    if (s & Qt::ShiftModifier) d |= VTERM_MOD_SHIFT;
    if (s & Qt::AltModifier) d |= VTERM_MOD_ALT;
    if (s & Qt::ControlModifier) d |= VTERM_MOD_CTRL;
    return static_cast<VTermModifier>(d);
}
