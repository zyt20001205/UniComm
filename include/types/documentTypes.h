#ifndef UNICOMM_DOCUMENTTYPES_H
#define UNICOMM_DOCUMENTTYPES_H

#include <QMetaObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace DocumentAction {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        // document
        DocumentUrl,
        DocumentName,

        // editor
        Cut,
        Copy,
        Paste,
        Duplicate,
        Search,
        Replace,

        // workspace
        SearchWorkspace,

        // navigate
        Goto,
        Prev,
        Next,

        // folding
        Expand,
        ExpandRecursively,
        ExpandAll,
        Collapse,
        CollapseRecursively,
        CollapseAll,

        // code
        Completion,
        Reformat,
        Comment,
        Rename,
        Definition,
        References,
        Implementation,
        TypeDefinition,

        // execution
        Run,
        Debug,

        // debug
        Watch,
        RunToCursor,
        ToggleBreakpoint
    };

    Q_ENUM_NS(Value)
}

#endif //UNICOMM_DOCUMENTTYPES_H
