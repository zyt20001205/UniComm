#ifndef UNICOMM_TOASTTYPES_H
#define UNICOMM_TOASTTYPES_H

#include <QMetaObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace ToastLevel {
    Q_NAMESPACE

    QML_ELEMENT

    enum Value {
        Error,
        Warning,
        Info,
        Success
    };

    Q_ENUM_NS(Value)
}

#endif //UNICOMM_TOASTTYPES_H
