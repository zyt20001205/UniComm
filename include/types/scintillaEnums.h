#ifndef UNICOMM_SCINTILLAENUMS_H
#define UNICOMM_SCINTILLAENUMS_H

#include <QMetaObject>
#include <QtQmlIntegration/qqmlintegration.h>
#include <Scintilla.h>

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
        Current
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

#endif //UNICOMM_SCINTILLAENUMS_H
