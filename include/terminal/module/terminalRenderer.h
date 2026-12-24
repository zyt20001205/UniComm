#ifndef UNICOMM_TERMINALRENDERER_H
#define UNICOMM_TERMINALRENDERER_H

#include <QFont>
#include <QPalette>

#include "terminal/module/terminalCast.h"

class TerminalRenderer {
    Q_DISABLE_COPY_MOVE(TerminalRenderer)

public:
    TerminalRenderer();

    ~TerminalRenderer();

    // public: font
    void fontSet(const QFont &font);

    [[nodiscard]] const QFont &fontGet() const { return m_font; }

    [[nodiscard]] QSize cellSizeGet() const { return m_cellSize; }

    // public: cursor
    [[nodiscard]] QRect cursorRectGet() const { return uni_cast<QRect>(cursorGet(), m_cellSize); }

    [[nodiscard]] bool cursorBlinkingGet() const {
        const auto cursor = cursorGet();
        return cursor.visible && cursor.viewport_has_value && cursor.blinking;
    }

    // public: render state
    [[nodiscard]] QRect renderStateUpdate(GhosttyTerminal terminal);

    void paint(QPainter *painter, const QRectF &clip, const QPalette &palette, bool focused, bool cursorOn) const;

private:
    // private: image
    [[nodiscard]] QRect imagesUpdate(GhosttyTerminal terminal, const QRect &viewport);

    // private: render state data
    [[nodiscard]] QSize gridSizeGet() const;

    [[nodiscard]] GhosttyRenderStateCursor cursorGet() const;

    [[nodiscard]] GhosttyRenderStateColors colorsGet() const;

    GhosttyRenderState m_renderState{};
    GhosttyRenderStateRowIterator m_rowIterator{};
    GhosttyRenderStateRowCells m_rowCells{};
    GhosttyRenderStateImageIterator m_imageIterator{};
    uint64_t m_imagesGeneration{};
    QList<TerminalImage> m_images;
    QFont m_font{};
    QSize m_cellSize{};
    int m_fontAscent{};
};

#endif //UNICOMM_TERMINALRENDERER_H
