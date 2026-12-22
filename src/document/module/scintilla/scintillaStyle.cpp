#include "document/module/scintilla/scintillaWidget.h"

#include <ILexer.h>
#include <Lexilla.h>

// public: element
void ScintillaWidget::elementDefine(const QVariantHash &session) {
    m_documentStyle.elements.insert(session);
    const auto end = session.cend();
    // if (const auto it = session.constFind("list"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_LIST, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("listBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_LIST_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("listSelected"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_LIST_SELECTED, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("listSelectedBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_LIST_SELECTED_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionText"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_TEXT, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("selectionBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionAdditionalText"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_ADDITIONAL_TEXT, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("selectionAdditionalBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_ADDITIONAL_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionSecondaryText"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_SECONDARY_TEXT, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionSecondaryBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_SECONDARY_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionInactiveText"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_TEXT, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("selectionInactiveBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("selectionInactiveAdditionalText"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_ADDITIONAL_TEXT, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("selectionInactiveAdditionalBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_ADDITIONAL_BACK, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("caret"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("caretAdditional"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_ADDITIONAL, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("caretLineBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK, colorAlphaGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("whiteSpace"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_WHITE_SPACE, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("whiteSpaceBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_WHITE_SPACE_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("hotSpotActive"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_HOT_SPOT_ACTIVE, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("hotSpotActiveBack"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_HOT_SPOT_ACTIVE_BACK, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("foldLine"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_FOLD_LINE, colorAlphaGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("hiddenLine"); it != end) send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_HIDDEN_LINE, colorAlphaGet(it->toString())); // NOLINT
}

// public: font
void ScintillaWidget::fontSet(const QString &family, const qreal size) {
    auto &style = m_documentStyle.styles[ScintillaStyle::Default];
    if (style.value("font") == family && style.value("size") == size) return;
    style["font"] = family;
    style["size"] = size;

    const auto name = family.toUtf8();
    const int points = qRound(size * SC_FONT_SIZE_MULTIPLIER);
    for (int type = 0; type <= STYLE_MAX; ++type) {
        styleSetFont(type, name.constData());
        styleSetSizeFractional(type, points);
    }
    emit fontChanged(family, size);
}

// public: lexer
void ScintillaWidget::lexerCreate(const QString &name) const {
    auto *lexer = CreateLexer(name.toUtf8().constData());
    if (!lexer) return;
    send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(lexer));
}

void ScintillaWidget::lexerClear() const {
    send(SCI_SETILEXER); // NOLINT
}

void ScintillaWidget::lexerPropertySet(const QString &key, const QString &value) const {
    send(SCI_SETPROPERTY, reinterpret_cast<uptr_t>(key.toUtf8().constData()), reinterpret_cast<sptr_t>(value.toUtf8().constData()));
}

void ScintillaWidget::lexerKeywordsSet(const QStringList &keywords, const int start) const {
    for (int i = 0; i < keywords.size(); ++i)
        send(SCI_SETKEYWORDS, start + i, reinterpret_cast<sptr_t>(keywords[i].toUtf8().constData()));
}

void ScintillaWidget::lexerColourise() const {
    send(SCI_COLOURISE, 0, -1); // NOLINT
}

// public: style
void ScintillaWidget::styleClear() {
    send(SCI_CLEARDOCUMENTSTYLE); // NOLINT
    m_documentStyle.styles.clear();
}

void ScintillaWidget::styleDefine(const int type, const QVariantHash &session) {
    m_documentStyle.styles[type].insert(session);
    const auto end = session.cend();
    if (const auto it = session.constFind("font"); it != end) send(SCI_STYLESETFONT, type, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    if (const auto it = session.constFind("size"); it != end) send(SCI_STYLESETSIZEFRACTIONAL, type, qRound(it->toDouble() * SC_FONT_SIZE_MULTIPLIER)); // NOLINT
    if (const auto it = session.constFind("bold"); it != end) send(SCI_STYLESETBOLD, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("weight"); it != end) send(SCI_STYLESETWEIGHT, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("stretch"); it != end) send(SCI_STYLESETSTRETCH, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("italic"); it != end) send(SCI_STYLESETITALIC, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("underline"); it != end) send(SCI_STYLESETUNDERLINE, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("fore"); it != end) send(SCI_STYLESETFORE, type, colorGet(it->toString())); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_STYLESETBACK, type, colorGet(it->toString())); // NOLINT
    // if (const auto it = session.constFind("eolFilled"); it != end) send(SCI_STYLESETEOLFILLED, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("characterSet"); it != end) send(SCI_STYLESETCHARACTERSET, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("case"); it != end) send(SCI_STYLESETCASE, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("visible"); it != end) send(SCI_STYLESETVISIBLE, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("changeable"); it != end) send(SCI_STYLESETCHANGEABLE, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("hotspot"); it != end) send(SCI_STYLESETHOTSPOT, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("checkMonospaced"); it != end) send(SCI_STYLESETCHECKMONOSPACED, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("representation"); it != end) send(SCI_STYLESETINVISIBLEREPRESENTATION, type, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
}

int ScintillaWidget::styleGet(const Scintilla::Position position) const {
    return send(SCI_GETSTYLEINDEXAT, position); // NOLINT
}

void ScintillaWidget::styleSet(const int type, const Utf16Index &index, const int length) const {
    const Scintilla::Position documentLength = lengthGet();
    Scintilla::Position start{};
    Scintilla::Position end = documentLength;
    if (index.line != -1) {
        start = positionGet(index);
        end = positionGet({index.line, index.character + length});
    }
    if (start < 0 || end > documentLength || end <= start) return;
    send(SCI_STARTSTYLING, start); // NOLINT
    send(SCI_SETSTYLING, end - start, type); // NOLINT
}

// private: color
int ScintillaWidget::colorGet(const QString &color) {
    return colorAlphaGet(color) & 0xFFFFFF;
}

int ScintillaWidget::colorAlphaGet(const QString &color) {
    const auto _color = QColor(color);
    return _color.red() | _color.green() << 8 | _color.blue() << 16 | _color.alpha() << 24;
}
