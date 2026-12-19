#ifndef UNICOMM_KEYSEQUENCE_H
#define UNICOMM_KEYSEQUENCE_H

#include <QKeySequence>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class KeySequence final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE QString toString(int combination) const {
        return QKeySequence(QKeyCombination::fromCombined(combination)).toString(QKeySequence::PortableText);
    }
};

#endif //UNICOMM_KEYSEQUENCE_H
