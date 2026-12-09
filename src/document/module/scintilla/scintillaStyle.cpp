#include "document/module/scintilla/scintillaWidget.h"

#include <ILexer.h>
#include <Lexilla.h>

// public: color
int ScintillaWidget::colorGet(const QString &color) {
    const auto _color = QColor(color);
    return _color.red() | _color.green() << 8 | _color.blue() << 16;
}

int ScintillaWidget::colorGet(const QString &color, const int alpha) {
    const auto _color = QColor(color);
    return _color.red() | _color.green() << 8 | _color.blue() << 16 | alpha << 24;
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
    if (session.contains("font")) send(SCI_STYLESETFONT, type, reinterpret_cast<sptr_t>(session["font"].toString().toUtf8().constData())); // NOLINT
    if (session.contains("size")) send(SCI_STYLESETSIZEFRACTIONAL, type, qRound(session["size"].toDouble() * SC_FONT_SIZE_MULTIPLIER)); // NOLINT
    // if (session.contains("bold")) send(SCI_STYLESETBOLD, type, session["bold"].toBool()); // NOLINT
    // if (session.contains("weight")) send(SCI_STYLESETWEIGHT, type, session["weight"].toInt()); // NOLINT
    // if (session.contains("stretch")) send(SCI_STYLESETSTRETCH, type, session["stretch"].toInt()); // NOLINT
    if (session.contains("italic")) send(SCI_STYLESETITALIC, type, session["italic"].toBool()); // NOLINT
    if (session.contains("underline")) send(SCI_STYLESETUNDERLINE, type, session["underline"].toBool()); // NOLINT
    if (session.contains("fore")) send(SCI_STYLESETFORE, type, session["fore"].toInt()); // NOLINT
    if (session.contains("back")) send(SCI_STYLESETBACK, type, session["back"].toInt()); // NOLINT
    // if (session.contains("eolFilled")) send(SCI_STYLESETEOLFILLED, type, session["eolFilled"].toBool()); // NOLINT
    // if (session.contains("characterSet")) send(SCI_STYLESETCHARACTERSET, type, session["characterSet"].toInt()); // NOLINT
    // if (session.contains("case")) send(SCI_STYLESETCASE, type, session["case"].toInt()); // NOLINT
    // if (session.contains("visible")) send(SCI_STYLESETVISIBLE, type, session["visible"].toBool()); // NOLINT
    // if (session.contains("changeable")) send(SCI_STYLESETCHANGEABLE, type, session["changeable"].toBool()); // NOLINT
    // if (session.contains("hotspot")) send(SCI_STYLESETHOTSPOT, type, session["hotspot"].toBool()); // NOLINT
    if (session.contains("checkMonospaced")) send(SCI_STYLESETCHECKMONOSPACED, type, session["checkMonospaced"].toBool()); // NOLINT
    // if (session.contains("representation")) send(SCI_STYLESETINVISIBLEREPRESENTATION, type, reinterpret_cast<sptr_t>(session["representation"].toString().toUtf8().constData())); // NOLINT
}

int ScintillaWidget::styleGet(const Scintilla::Position position) const {
    return send(SCI_GETSTYLEAT, position); // NOLINT
}

void ScintillaWidget::styleSet(const int type, const int startLine, const int startCharacter, int length) const {
    Scintilla::Position start{};
    if (startLine != -1) {
        start = positionGet(startLine, startCharacter);
        const Scintilla::Position end = positionGet(startLine, startCharacter + length);
        length = static_cast<int>(end - start);
    } else {
        length = static_cast<int>(lengthGet());
    }
    if (start < 0 || start + length > lengthGet() || length <= 0) {
        // qDebug() << "long string skipped (this is lua language server bug)";
        return;
    }
    send(SCI_STARTSTYLING, start); // NOLINT
    send(SCI_SETSTYLING, length, type); // NOLINT
}
