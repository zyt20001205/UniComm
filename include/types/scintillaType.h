#ifndef UNICOMM_SCINTILLATYPE_H
#define UNICOMM_SCINTILLATYPE_H

#include <compare>
#include <QColor>
#include <QMetaObject>
#include <QPoint>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>
#include <ScintillaTypes.h>
#include <Scintilla.h>

struct Utf8Index {
    int line{};
    int character{};
};

struct Utf16Index {
    Q_GADGET

    QML_VALUE_TYPE(utf16Index)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(int line MEMBER line)
    Q_PROPERTY(int character MEMBER character)

public:
    int line{};
    int character{};

    auto operator<=>(const Utf16Index &) const = default;
};

struct Utf32Index {
    int line{};
    int character{};
};

template<typename T>
struct Range {
    T start{};
    T end{};

    [[nodiscard]] bool contains(const T &index) const {
        return start <= index && index <= end;
    }

    bool operator==(const Range &) const = default;
};

using PositionRange = Range<Scintilla::Position>;
using Utf8IndexRange = Range<Utf8Index>;
using Utf16IndexRange = Range<Utf16Index>;
using Utf32IndexRange = Range<Utf32Index>;

inline constexpr Utf16IndexRange FullRange{{-1, -1}, {-1, -1}};

struct Utf16IndexRangeValueType : private Utf16IndexRange {
    Q_GADGET

    QML_FOREIGN(Utf16IndexRange)
    QML_EXTENDED(Utf16IndexRangeValueType)
    QML_VALUE_TYPE(utf16IndexRange)
    QML_STRUCTURED_VALUE
    Q_PROPERTY(Utf16Index start MEMBER start)
    Q_PROPERTY(Utf16Index end MEMBER end)
};

template<typename T>
struct TextEdit {
    Range<T> range{};
    QString text{};
};

using PositionTextEdit = TextEdit<Scintilla::Position>;
using Utf8TextEdit = TextEdit<Utf8Index>;
using Utf16TextEdit = TextEdit<Utf16Index>;
using Utf32TextEdit = TextEdit<Utf32Index>;

struct ViewportPoint {
    QPoint value{};
};

struct GlobalPoint {
    QPoint value{};
};

struct MarginColor {
    Utf16IndexRange range;
    QColor color;
};

namespace ScintillaCodePage {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        None = -1,
        SingleByte = 0,
        Shift_JIS = 932,
        GBK = 936,
        UHC = 949,
        Big5 = 950,
        Johab = 1361,
        UTF_8 = SC_CP_UTF8
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaEolMode {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        None = -1,
        CRLF = SC_EOL_CRLF,
        CR = SC_EOL_CR,
        LF = SC_EOL_LF
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaFoldAction {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Contract = SC_FOLDACTION_CONTRACT,
        Expand = SC_FOLDACTION_EXPAND,
        Toggle = SC_FOLDACTION_TOGGLE
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaIndicator {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Typo = INDICATOR_CONTAINER,
        Hint,
        Info,
        Warning,
        Error,
        Password,
        Highlight,
        Read,
        Write,
        Hyperlink,
        Result,
        Current,
        Placeholder,
        PlaceholderCurrent
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaMargin {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Symbol = SC_MARGIN_SYMBOL,
        Number = SC_MARGIN_NUMBER,
        Breakpoint = SC_MARGIN_COLOUR + 1,
        Color
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaMarker {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        BreakpointEnabled,
        BreakpointDisabled,
        Debug,
        DebugLine,
        Hint,
        FolderEnd = SC_MARKNUM_FOLDEREND,
        FolderOpenMid = SC_MARKNUM_FOLDEROPENMID,
        FolderMidTail = SC_MARKNUM_FOLDERMIDTAIL,
        FolderTail = SC_MARKNUM_FOLDERTAIL,
        FolderSub = SC_MARKNUM_FOLDERSUB,
        Folder = SC_MARKNUM_FOLDER,
        FolderOpen = SC_MARKNUM_FOLDEROPEN
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaStyle {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Unused,
        Default = STYLE_DEFAULT,
        LineNumber = STYLE_LINENUMBER,
        BraceLight = STYLE_BRACELIGHT,
        BraceBad = STYLE_BRACEBAD,
        ControlChar = STYLE_CONTROLCHAR,
        IndentGuide = STYLE_INDENTGUIDE,
        CallTip = STYLE_CALLTIP,
        FoldDisplayText = STYLE_FOLDDISPLAYTEXT,
        LastPredefined = STYLE_LASTPREDEFINED,

        // keep semantic tokens and annotations above the HTML lexer's styles (0-127).
        Namespace = 128,
        Type,
        Class,
        Enum,
        Interface,
        Struct,
        TypeParameter,
        Parameter,
        Variable,
        Property,
        EnumMember,
        Event,
        FunctionCall,
        FunctionDeclaration,
        Method,
        Macro,
        Keyword,
        Modifier,
        Comment,
        String,
        Number,
        Regexp,
        Operator,
        Decorator,
        Label,

        Annotation,
        EolAnnotation
    };

    Q_ENUM_NS(Value)
}

namespace ScintillaWhiteSpace {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Invisible = SCWS_INVISIBLE,
        VisibleAlways = SCWS_VISIBLEALWAYS,
        VisibleAfterIndent = SCWS_VISIBLEAFTERINDENT,
        VisibleOnlyInIndent = SCWS_VISIBLEONLYININDENT
    };

    Q_ENUM_NS(Value)
}

#endif //UNICOMM_SCINTILLATYPE_H
