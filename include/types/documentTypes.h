#ifndef UNICOMM_DOCUMENTTYPES_H
#define UNICOMM_DOCUMENTTYPES_H

#include <QMetaObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace DocumentAction {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Cut,
        Copy,
        Paste,
        Search,
        Replace,
        Definition,
        References,
        Implementation,
        TypeDefinition
    };

    Q_ENUM_NS(Value)
}

#endif //UNICOMM_DOCUMENTTYPES_H
