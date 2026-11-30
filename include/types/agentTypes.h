#ifndef UNICOMM_AGENTTYPES_H
#define UNICOMM_AGENTTYPES_H

#include <QMetaObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace AgentState {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Ready,
        Abort,
        Error,
        Complete,

        Listen,
        STT,
        Pre,
        Compact,
        Request,
        Think,
        Response,
        ToolCall,
        Permission,
        UserInput,
        ToolExec,
        Speak
    };

    Q_ENUM_NS(Value)
}

namespace AgentMode {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Chat,
        Read,
        Write,
        FullAccess
    };

    Q_ENUM_NS(Value)
}

#endif //UNICOMM_AGENTTYPES_H
