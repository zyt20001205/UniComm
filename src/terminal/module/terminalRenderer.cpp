#include "terminal/module/terminalRenderer.h"

#include <algorithm>
#include <QHash>
#include <QPainter>

// public
TerminalRenderer::TerminalRenderer() {
    if (ghostty_render_state_new(nullptr, &m_renderState) != GHOSTTY_SUCCESS ||
        ghostty_render_state_row_iterator_new(nullptr, &m_rowIterator) != GHOSTTY_SUCCESS ||
        ghostty_render_state_row_cells_new(nullptr, &m_rowCells) != GHOSTTY_SUCCESS ||
        ghostty_render_state_image_iterator_new(nullptr, &m_imageIterator) != GHOSTTY_SUCCESS)
        qFatal("Failed to allocate Ghostty render state");
}

TerminalRenderer::~TerminalRenderer() {
    ghostty_render_state_image_iterator_free(m_imageIterator);
    ghostty_render_state_row_cells_free(m_rowCells);
    ghostty_render_state_row_iterator_free(m_rowIterator);
    ghostty_render_state_free(m_renderState);
}

// public: font
void TerminalRenderer::fontSet(const QFont &font) {
    m_font = font;
    const QFontMetricsF metrics(font);
    m_cellSize = {qMax(1, qCeil(metrics.horizontalAdvance('M'))), qMax(1, qCeil(metrics.lineSpacing()))};
    m_fontAscent = qCeil(metrics.ascent());
    // Pixel-sized images can keep the same grid position while their origin moves.
    m_imagesGeneration = 0;
}

// public: render state
QRect TerminalRenderer::renderStateUpdate(const GhosttyTerminal terminal) {
    const auto previous = cursorGet();
    if (ghostty_render_state_update(m_renderState, terminal) != GHOSTTY_SUCCESS) return {};
    GhosttyRenderStateDirty dirty{};
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_DIRTY, &dirty);

    const auto grid = gridSizeGet();
    const int width = grid.width() * m_cellSize.width();
    const QRect viewport(0, 0, width, grid.height() * m_cellSize.height());
    QRect damage = imagesUpdate(terminal, viewport);
    if (dirty == GHOSTTY_RENDER_STATE_DIRTY_FULL) return viewport;
    if (dirty == GHOSTTY_RENDER_STATE_DIRTY_PARTIAL) {
        ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_ROW_ITERATOR, &m_rowIterator);
        uint16_t row;
        while (ghostty_render_state_row_iterator_next_dirty(m_rowIterator, &row))
            damage |= QRect(0, row * m_cellSize.height(), width, m_cellSize.height());
    }
    const auto cursor = cursorGet();
    const auto oldRect = uni_cast<QRect>(previous, m_cellSize);
    const auto newRect = uni_cast<QRect>(cursor, m_cellSize);
    if (oldRect != newRect || previous.visible != cursor.visible ||
        previous.visual_style != cursor.visual_style || previous.blinking != cursor.blinking) {
        // A block cursor can cover a double-width glyph.
        if (previous.visible && !oldRect.isEmpty()) damage |= oldRect.adjusted(-1, -1, m_cellSize.width() + 1, 1);
        if (cursor.visible && !newRect.isEmpty()) damage |= newRect.adjusted(-1, -1, m_cellSize.width() + 1, 1);
    }
    return damage;
}

void TerminalRenderer::paint(QPainter *painter, const QRectF &clip, const QPalette &palette, const bool focused, const bool cursorOn) const {
    const auto grid = gridSizeGet();
    if (grid.isEmpty()) return;
    const int w = m_cellSize.width();
    const int h = m_cellSize.height();
    const int first = qMax(0, qFloor(clip.left() / w) - 1);
    const int last = qMin(grid.width(), qCeil(clip.right() / w));
    const auto cursor = cursorGet();
    const auto cursorRect = uni_cast<QRect>(cursor, m_cellSize);
    const bool drawCursor = cursor.visible && !cursorRect.isEmpty() && (cursorOn || !focused);
    const auto shape = focused ? cursor.visual_style : GHOSTTY_CURSOR_STYLE_BLOCK_HOLLOW;
    const auto colors = colorsGet();
    const auto background = uni_cast<QColor>(colors.background);
    painter->fillRect(clip, background);
    painter->setFont(m_font);
    QFont current = m_font;

    auto rowIterator = m_rowIterator;
    auto rowCells = m_rowCells;
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_ROW_ITERATOR, &rowIterator);
    for (int row = 0; row * h < clip.bottom() && ghostty_render_state_row_iterator_next(rowIterator); ++row) {
        const int y = row * h;
        if (y + h <= clip.top()) continue;
        GhosttyRenderStateRowSelection selection{sizeof(selection)};
        const bool selected = ghostty_render_state_row_get(rowIterator, GHOSTTY_RENDER_STATE_ROW_DATA_SELECTION, &selection) == GHOSTTY_SUCCESS;
        if (ghostty_render_state_row_get(rowIterator, GHOSTTY_RENDER_STATE_ROW_DATA_CELLS, &rowCells) != GHOSTTY_SUCCESS) continue;
        for (int col = first; col < last; ++col) {
            if (ghostty_render_state_row_cells_select(rowCells, col) != GHOSTTY_SUCCESS) break;
            GhosttyCell raw{};
            GhosttyCellWide wide{};
            ghostty_render_state_row_cells_get(rowCells, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_RAW, &raw);
            ghostty_cell_get(raw, GHOSTTY_CELL_DATA_WIDE, &wide);
            if (wide == GHOSTTY_CELL_WIDE_SPACER_TAIL) continue;
            const int span = wide == GHOSTTY_CELL_WIDE_WIDE ? 2 : 1;
            const QRect rect(col * w, y, w * span, h);

            GhosttyStyle style{};
            GhosttyColorRgb fg{}, bg{};
            ghostty_render_state_row_cells_get(rowCells, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_STYLE, &style);
            if (ghostty_render_state_row_cells_get(rowCells, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_FG_COLOR, &fg) != GHOSTTY_SUCCESS)
                fg = colors.foreground;
            if (ghostty_render_state_row_cells_get(rowCells, GHOSTTY_RENDER_STATE_ROW_CELLS_DATA_BG_COLOR, &bg) != GHOSTTY_SUCCESS)
                bg = colors.background;
            if (style.flags & GHOSTTY_STYLE_FLAG_INVERSE) std::swap(fg, bg);
            QColor fore = uni_cast<QColor>(fg);
            QColor back = uni_cast<QColor>(bg);
            if (style.flags & GHOSTTY_STYLE_FLAG_FAINT)
                fore = QColor((fg.r * 55 + bg.r * 45) / 100, (fg.g * 55 + bg.g * 45) / 100, (fg.b * 55 + bg.b * 45) / 100);
            if (selected && col <= selection.end_x && col + span > selection.start_x) {
                fore = palette.highlightedText().color();
                back = palette.highlight().color();
            }
            const bool active = drawCursor && rect.topLeft() == cursorRect.topLeft();
            const auto cursorColor = colors.cursor_has_value ? uni_cast<QColor>(colors.cursor) : fore;
            if (active && shape == GHOSTTY_CURSOR_STYLE_BLOCK) {
                fore = back;
                back = cursorColor;
            }
            if (back != background) painter->fillRect(rect, back);

            const auto text = uni_cast<QString>(rowCells);
            if (!text.isEmpty() && !(style.flags & GHOSTTY_STYLE_FLAG_INVISIBLE)) {
                bool link = false;
                ghostty_cell_get(raw, GHOSTTY_CELL_DATA_HAS_HYPERLINK, &link);
                QFont font = m_font;
                font.setBold(style.flags & GHOSTTY_STYLE_FLAG_BOLD);
                font.setItalic(style.flags & GHOSTTY_STYLE_FLAG_ITALIC);
                font.setStrikeOut(style.flags & GHOSTTY_STYLE_FLAG_STRIKETHROUGH);
                font.setOverline(style.flags & GHOSTTY_STYLE_FLAG_OVERLINE);
                font.setUnderline(link || GHOSTTY_STYLE_UNDERLINE(style));
                if (current != font) painter->setFont(current = font);
                painter->setPen(fore);
                painter->drawText(QPoint(rect.x(), y + m_fontAscent), text);
            }
            if (!active) continue;
            if (shape == GHOSTTY_CURSOR_STYLE_BAR)
                painter->fillRect(rect.x(), y, qMax(1, w / 8), h, cursorColor);
            else if (shape == GHOSTTY_CURSOR_STYLE_UNDERLINE)
                painter->fillRect(rect.x(), y + h - qMax(1, h / 10), rect.width(), qMax(1, h / 10), cursorColor);
            else if (shape == GHOSTTY_CURSOR_STYLE_BLOCK_HOLLOW) {
                painter->setPen(cursorColor);
                painter->drawRect(rect.adjusted(0, 0, -1, -1));
            }
        }
    }
    if (!m_images.isEmpty()) {
        const QRectF visible = clip.intersected(QRectF(0, 0, grid.width() * w, grid.height() * h));
        painter->save();
        painter->setClipRect(visible, Qt::IntersectClip);
        for (const auto &placement: m_images) {
            if (visible.intersects(placement.target))
                painter->drawImage(placement.target, placement.image, placement.source);
        }
        painter->restore();
    }
    ghostty_render_state_clean(m_renderState);
}

// private: image
QRect TerminalRenderer::imagesUpdate(const GhosttyTerminal terminal, const QRect &viewport) {
    uint64_t generation{};
    if (ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_IMAGE_PLACEMENTS_GENERATION, &generation) != GHOSTTY_SUCCESS ||
        generation == m_imagesGeneration) return {};

    GhosttyKittyGraphics graphics{};
    if (ghostty_terminal_get(terminal, GHOSTTY_TERMINAL_DATA_KITTY_GRAPHICS, &graphics) != GHOSTTY_SUCCESS ||
        ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_IMAGE_ITERATOR, &m_imageIterator) != GHOSTTY_SUCCESS) return {};

    // Placements change on scroll, but the pixel generation stays the same.
    QHash<uint64_t, QImage> pixels;
    for (const auto &placement: std::as_const(m_images)) pixels.insert(placement.generation, placement.image);
    QList<TerminalImage> images;
    while (ghostty_render_state_image_iterator_next(m_imageIterator)) {
        auto placement = uni_cast<TerminalImage>(m_imageIterator, m_cellSize);
        if (!placement.target.intersects(viewport)) continue;

        auto &image = pixels[placement.generation];
        if (image.isNull()) image = uni_cast<QImage>(ghostty_kitty_graphics_image(graphics, placement.id));
        if (image.isNull()) continue;
        placement.image = image;
        images.append(std::move(placement));
    }
    std::ranges::stable_sort(images, {}, &TerminalImage::z);

    QRect damage;
    for (const auto &placement: std::as_const(m_images)) damage |= placement.target.intersected(viewport).toAlignedRect();
    for (const auto &placement: std::as_const(images)) damage |= placement.target.intersected(viewport).toAlignedRect();
    m_images = std::move(images);
    m_imagesGeneration = generation;
    return damage;
}

// private: render state data
QSize TerminalRenderer::gridSizeGet() const {
    uint16_t rows{}, cols{};
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_COLS, &cols);
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_ROWS, &rows);
    return {cols, rows};
}

GhosttyRenderStateCursor TerminalRenderer::cursorGet() const {
    GhosttyRenderStateCursor cursor{sizeof(cursor)};
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_CURSOR, &cursor);
    return cursor;
}

GhosttyRenderStateColors TerminalRenderer::colorsGet() const {
    GhosttyRenderStateColors colors{sizeof(colors)};
    ghostty_render_state_get(m_renderState, GHOSTTY_RENDER_STATE_DATA_COLORS, &colors);
    return colors;
}
