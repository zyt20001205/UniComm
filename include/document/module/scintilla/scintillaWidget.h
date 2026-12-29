#ifndef UNICOMM_SCINTILLAWIDGET_H
#define UNICOMM_SCINTILLAWIDGET_H

#include <ScintillaEdit.h>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>
#include <type_traits>

#include "types/scintillaType.h"

class QPainter;
class QQuickWidget;

class ScintillaWidget final : public ScintillaEdit {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ScintillaWidget is created by C++.")
    Q_PROPERTY(QString pattern MEMBER m_pattern NOTIFY searchChanged)
    Q_PROPERTY(bool matchCase MEMBER m_matchCase NOTIFY searchChanged)
    Q_PROPERTY(bool wholeWord MEMBER m_wholeWord NOTIFY searchChanged)
    Q_PROPERTY(bool wordStart MEMBER m_wordStart NOTIFY searchChanged)
    Q_PROPERTY(bool regExp MEMBER m_regExp NOTIFY searchChanged)
    Q_PROPERTY(int matchIndex READ matchIndexGet NOTIFY matchesChanged)
    Q_PROPERTY(int matchCount READ matchCountGet NOTIFY matchesChanged)

public:
    template<typename To, typename From>
    [[nodiscard]] Range<To> cast(const Range<From> &from) const {
        return Range<To>{
            cast<To>(from.start),
            cast<To>(from.end)
        };
    }

    template<typename To, typename From>
    [[nodiscard]] To cast(const From &from) const {
        static_assert(coordinateType<To> && coordinateType<From>);

        if constexpr (std::is_same_v<To, From>) {
            return from;
        } else if constexpr (pointType<To> && pointType<From>) {
            return pointCast<To>(from);
        } else if constexpr (std::is_same_v<From, GlobalPoint>) {
            return cast<To>(cast<ViewportPoint>(from));
        } else if constexpr (std::is_same_v<To, GlobalPoint>) {
            return pointCast<GlobalPoint>(cast<ViewportPoint>(from));
        } else if constexpr (std::is_same_v<To, Scintilla::Position>) {
            return positionFrom(from);
        } else if constexpr (std::is_same_v<From, Scintilla::Position>) {
            return positionCast<To>(from);
        } else {
            return cast<To>(cast<Scintilla::Position>(from));
        }
    }

    explicit ScintillaWidget(QWidget *parent = nullptr);

    ~ScintillaWidget() override = default;

    // scintillaCoordinate
    [[nodiscard]] Scintilla::Position positionGet(const Utf16Index &index = {-1, -1}) const;

    void positionSet(Scintilla::Position position) const;

    [[nodiscard]] Scintilla::Position closePositionGet(const ViewportPoint &point) const;

    [[nodiscard]] Utf16Index indexGet() const;

    void indexSet(const Utf16Index &index) const;

    [[nodiscard]] bool atLineEnd() const;

    [[nodiscard]] Utf16IndexRange wordIndexGet(Scintilla::Position position = -1, bool onlyWordCharacters = true) const;

    // scintillaDecoration
    void annotationClear() const;

    void annotationSet(int line, const QString &annotation) const;

    void eolAnnotationClear() const;

    void eolAnnotationSet(int line, const QString &annotation) const;

    void braceHighlight(const QSet<QChar> &braces) const;

    void indicatorDefine(ScintillaIndicator::Value type, const QVariantHash &session);

    void indicatorFill(ScintillaIndicator::Value type, const Utf16IndexRange &range, int time = -1) const;

    void indicatorClear(ScintillaIndicator::Value type, const Utf16IndexRange &range = FullRange) const;

    [[nodiscard]] int indicatorGet(Scintilla::Position position) const;

    // scintillaDocument
    [[nodiscard]] ScintillaCodePage::Value codePageGet() const;

    [[nodiscard]] ScintillaEolMode::Value eolModeGet() const;

    void eolModeSet(ScintillaEolMode::Value eolMode) const;

    void documentShare(ScintillaWidget *target) const;

    [[nodiscard]] bool modifyGet() const;

    [[nodiscard]] bool readonlyGet() const;

    void readonlySet(bool status) const;

    void savepointSet() const;

    [[nodiscard]] Scintilla::Position lengthGet() const;

    [[nodiscard]] int lineCountGet() const;

    [[nodiscard]] bool useTabsGet() const;

    void useTabsSet(bool status) const;

    [[nodiscard]] int tabWidthGet() const;

    void tabWidthSet(int width) const;

    [[nodiscard]] int indentWidthGet() const;

    void indentWidthSet(int width) const;

    [[nodiscard]] int lineIndentGet(int line) const;

    // -1 selects all lines or preserves each line's current width in columns.
    void lineIndentSet(int line = -1, int width = -1) const;

    void tabIndentsSet(bool status) const;

    void backspaceUnindentsSet(bool status) const;

    [[nodiscard]] bool undoable() const;

    [[nodiscard]] bool redoable() const;

    void undoBegin() const;

    void undoEnd() const;

    void undoClear() const;

    // scintillaEditing
    void pairClose(QChar open, QChar close) const;

    [[nodiscard]] bool pairDelete(const QHash<QChar, QChar> &pairs) const;

    [[nodiscard]] bool pairSkip(QChar ch) const;

    void pairSurround(QChar open, QChar close) const;

    // scintillaMargin
    void marginDefine(int col, const QVariantHash &session);

    void marginColorSet(const QList<MarginColor> &colors);

    void marginTextSet(int line, const QString &text) const;

    [[nodiscard]] int marginCountGet() const;

    [[nodiscard]] int marginWidthGet(int col = -1) const;

    void markerDefine(ScintillaMarker::Value type, const QVariantHash &session);

    void markerAdd(ScintillaMarker::Value type, int line, int time = -1) const;

    void markerDelete(ScintillaMarker::Value type, int line = -1) const;

    [[nodiscard]] int markerGet(int line) const;

    // scintillaSearch
    [[nodiscard]] int matchIndexGet() const;

    [[nodiscard]] int matchCountGet() const;

    Q_INVOKABLE void searchPrev();

    Q_INVOKABLE void searchNext();

    Q_INVOKABLE void replace(const QString &text);

    Q_INVOKABLE void replaceAll(const QString &text);

    [[nodiscard]] PositionRange targetGet() const;

    void targetSet(const PositionRange &range) const;

    void targetReplace(const QString &text) const;

    [[nodiscard]] Scintilla::Position targetSearch(const QString &text) const;

    // scintillaSelection
    [[nodiscard]] QVariantHash selectionInfoGet() const;

    [[nodiscard]] Utf16IndexRange selectionGet() const;

    void selectionSet(const Utf16IndexRange &range) const;

    void selectionSet(const QList<PositionRange> &ranges) const;

    Q_INVOKABLE [[nodiscard]] QString textGetSelected() const;

    void textSetSelected(const QString &text) const;

    [[nodiscard]] bool copiable() const;

    [[nodiscard]] bool pastable() const;

    // scintillaSnippet
    [[nodiscard]] bool snippetActive() const;

    void snippetInsert(const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits);

    [[nodiscard]] bool snippetNext();

    [[nodiscard]] bool snippetPrev();

    void snippetCancel();

    // scintillaStyle
    void elementDefine(const QVariantHash &session);

    void fontSet(const QString &family, qreal size);

    void lexerCreate(const QString &name) const;

    void lexerClear() const;

    void lexerPropertySet(const QString &key, const QString &value) const;

    void lexerKeywordsSet(const QStringList &keywords, int start = 0) const;

    void lexerColourise() const;

    void styleClear();

    void styleDefine(int type, const QVariantHash &session);

    [[nodiscard]] int styleGet(Scintilla::Position position) const;

    void styleSet(int type, const Utf16Index &index = {-1, -1}, int length = -1) const;

    // scintillaText
    void lineDuplicate() const;

    [[nodiscard]] int lineGet(Scintilla::Position position) const;

    [[nodiscard]] QString linesGet(int startLine, int lineCount) const;

    void linesSet(const QStringList &texts, const QList<int> &startLines, const QList<int> &lineCounts) const;

    void textAppend(const QString &text) const;

    void textClear() const;

    [[nodiscard]] QString textGet(const Utf16IndexRange &range = FullRange) const;

    void textSet(const Utf16TextEdit &edit) const;

    void textSet(const QList<Utf16TextEdit> &edits) const;

    // scintillaView
    [[nodiscard]] bool eolViewGet() const;

    void eolViewSet(bool status) const;

    [[nodiscard]] ScintillaWhiteSpace::Value whiteSpaceViewGet() const;

    void whiteSpaceViewSet(ScintillaWhiteSpace::Value mode) const;

    [[nodiscard]] int firstVisibleLineGet() const;

    void firstVisibleLineSet(int line) const;

    void focusSet(bool status) const;

    void foldDefine(const QVariantHash &session);

    void foldLevelSet(int line, int level) const;

    [[nodiscard]] QList<int> foldedLinesGet() const;

    void foldedLinesSet(const QList<int> &lines) const;

    void foldCurrent(ScintillaFoldAction::Value action) const;

    void foldRecursively(ScintillaFoldAction::Value action) const;

    void foldAll(ScintillaFoldAction::Value action) const;

    [[nodiscard]] int lineHeightGet() const;

    void lineHeightSet(qreal ratio);

signals:
    void fontChanged(const QString &family, qreal size);

    void lineHeightChanged(qreal ratio);

    void searchChanged();

    void matchesChanged();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    template<typename T>
    static constexpr bool coordinateType = std::is_same_v<T, Scintilla::Position>
                                           || std::is_same_v<T, Utf8Index>
                                           || std::is_same_v<T, Utf16Index>
                                           || std::is_same_v<T, Utf32Index>
                                           || std::is_same_v<T, ViewportPoint>
                                           || std::is_same_v<T, GlobalPoint>;

    template<typename T>
    static constexpr bool pointType = std::is_same_v<T, ViewportPoint>
                                      || std::is_same_v<T, GlobalPoint>;

    template<typename To, typename From>
    [[nodiscard]] To pointCast(const From &from) const {
        if constexpr (std::is_same_v<To, GlobalPoint>) return GlobalPoint{viewport()->mapToGlobal(from.value)};
        else return ViewportPoint{viewport()->mapFromGlobal(from.value)};
    }

    template<typename To>
    [[nodiscard]] To positionCast(const Scintilla::Position position) const {
        if constexpr (std::is_same_v<To, Utf8Index>) return utf8IndexFrom(position);
        else if constexpr (std::is_same_v<To, Utf16Index>) return utf16IndexFrom(position);
        else if constexpr (std::is_same_v<To, Utf32Index>) return utf32IndexFrom(position);
        else return viewportPointFrom(position);
    }

    // scintillaCoordinate
    [[nodiscard]] Scintilla::Position positionFrom(const Utf8Index &index) const;

    [[nodiscard]] Scintilla::Position positionFrom(const Utf16Index &index) const;

    [[nodiscard]] Scintilla::Position positionFrom(const Utf32Index &index) const;

    [[nodiscard]] Scintilla::Position positionFrom(const ViewportPoint &point) const;

    [[nodiscard]] Utf8Index utf8IndexFrom(Scintilla::Position position) const;

    [[nodiscard]] Utf16Index utf16IndexFrom(Scintilla::Position position) const;

    [[nodiscard]] Utf32Index utf32IndexFrom(Scintilla::Position position) const;

    [[nodiscard]] ViewportPoint viewportPointFrom(Scintilla::Position position) const;

    // scintillaDecoration
    void indicatorFillRange(ScintillaIndicator::Value type, const PositionRange &range) const;

    QList<ScintillaIndicator::Value> m_stripes;

    // scintillaDocument
    struct DocumentStyle {
        QVariantHash elements{};
        QVariantHash fold{};
        QMap<ScintillaIndicator::Value, QVariantHash> indicators{};
        QMap<int, QVariantHash> margins{};
        QMap<ScintillaMarker::Value, QVariantHash> markers{};
        QMap<int, QVariantHash> styles{};
        qreal lineHeight{1.0};
    };

    DocumentStyle m_documentStyle{};

    // scintillaMargin
    using MarginPainter = std::function<void(QPainter &painter, const QRect &cell, int line)>;

    [[nodiscard]] MarginPainter breakpointPainter(const QVariantHash &session) const;

    [[nodiscard]] MarginPainter colorPainter(const QVariantHash &session) const;

    QHash<int, QList<MarginColor>> m_marginColors;
    QMap<int, MarginPainter> m_marginPainters;

    // scintillaSearch
    void search();

    void searchSelect(int index);

    QString m_pattern;
    bool m_matchCase{};
    bool m_wholeWord{};
    bool m_wordStart{};
    bool m_regExp{};

    QList<PositionRange> m_matches;
    int m_matchIndex{};

    // scintillaSnippet
    struct Snippet {
        struct Stop {
            QList<PositionRange> ranges{};
            QStringList choices{};
        };

        QList<Stop> stops{};
        qsizetype index{};
    };

    [[nodiscard]] static QString snippetParse(const QString &text, Snippet &snippet);

    void snippetHighlight() const;

    void snippetUpdate(Scintilla::Update updated);

    void snippetModified(Scintilla::ModificationFlags type, Scintilla::Position position, Scintilla::Position length);

    Snippet m_snippet{};

    // scintillaStyle
    [[nodiscard]] static int colorGet(const QString &color);

    [[nodiscard]] static int colorAlphaGet(const QString &color);

    // scintillaText
    [[nodiscard]] PositionRange editRangeGet(const Utf16IndexRange &range) const;

    void textSet(QList<PositionTextEdit> &changes) const;

    // scintillaView
    class ScrollBar;

    [[nodiscard]] int foldHeaderGet() const;

    void scrollBarInit();
};

#endif //UNICOMM_SCINTILLAWIDGET_H
