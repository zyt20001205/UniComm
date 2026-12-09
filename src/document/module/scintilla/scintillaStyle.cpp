#include "document/module/scintilla/scintillaWidget.h"

#include <ILexer.h>
#include <Lexilla.h>

// public: color
int ScintillaWidget::colorGet(const QString &color) {
    const auto _color = QColor(color);
    return _color.red() | _color.green() << 8 | _color.blue() << 16;
}

int ScintillaWidget::colorGet(const QString &color, const int alpha) {
    return colorGet(color) | (alpha << 24);
}

// public: lexer
void ScintillaWidget::lexerCreate(const QString &name) const {
    auto *lexer = CreateLexer(name.toUtf8().constData());
    if (!lexer) return;
    send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(lexer));
}

void ScintillaWidget::lexerPropertySet(const QString &key, const QString &value) const {
    send(SCI_SETPROPERTY, reinterpret_cast<uptr_t>(key.toUtf8().constData()), reinterpret_cast<sptr_t>(value.toUtf8().constData()));
}

void ScintillaWidget::lexerKeywordsSet(const int index, const QString &keywords) const {
    send(SCI_SETKEYWORDS, index, reinterpret_cast<sptr_t>(keywords.toUtf8().constData()));
}

void ScintillaWidget::lexerColourise() const {
    send(SCI_COLOURISE, 0, -1); // NOLINT
}

// public: style
void ScintillaWidget::styleDefine(const int type, const QVariantHash &session) const {
    const auto end = session.cend();
    if (const auto it = session.constFind("font"); it != end) send(SCI_STYLESETFONT, type, reinterpret_cast<sptr_t>(it->toString().toUtf8().constData())); // NOLINT
    if (const auto it = session.constFind("size"); it != end) send(SCI_STYLESETSIZEFRACTIONAL, type, qRound(it->toDouble() * SC_FONT_SIZE_MULTIPLIER)); // NOLINT
    // if (const auto it = session.constFind("bold"); it != end) send(SCI_STYLESETBOLD, type, it->toBool()); // NOLINT
    // if (const auto it = session.constFind("weight"); it != end) send(SCI_STYLESETWEIGHT, type, it->toInt()); // NOLINT
    // if (const auto it = session.constFind("stretch"); it != end) send(SCI_STYLESETSTRETCH, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("italic"); it != end) send(SCI_STYLESETITALIC, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("underline"); it != end) send(SCI_STYLESETUNDERLINE, type, it->toBool()); // NOLINT
    if (const auto it = session.constFind("fore"); it != end) send(SCI_STYLESETFORE, type, it->toInt()); // NOLINT
    if (const auto it = session.constFind("back"); it != end) send(SCI_STYLESETBACK, type, it->toInt()); // NOLINT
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

void ScintillaWidget::styleSet(const int type, const int startLine, const int startCharacter, const int length) const {
    const Scintilla::Position documentLength = lengthGet();
    Scintilla::Position start{};
    Scintilla::Position end = documentLength;
    if (startLine != -1) {
        start = positionGet(startLine, startCharacter);
        end = positionGet(startLine, startCharacter + length);
    }
    if (start < 0 || end > documentLength || end <= start) return;
    send(SCI_STARTSTYLING, start); // NOLINT
    send(SCI_SETSTYLING, end - start, type); // NOLINT
}
