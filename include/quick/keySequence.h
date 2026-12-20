#ifndef UNICOMM_KEYSEQUENCE_H
#define UNICOMM_KEYSEQUENCE_H

#include <QEvent>
#include <QKeySequence>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class KeySequence final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Q_INVOKABLE int modifier(const int key) const {
        switch (key) {
            case Qt::Key_Control: return Qt::ControlModifier;
            case Qt::Key_Shift: return Qt::ShiftModifier;
            case Qt::Key_Alt: return Qt::AltModifier;
            case Qt::Key_Meta: return Qt::MetaModifier;
            case Qt::Key_AltGr: return Qt::GroupSwitchModifier;
            default: return Qt::NoModifier;
        }
    }

    Q_INVOKABLE void shortcutOverrideSet(QObject *editor, const bool enabled) {
        if (enabled) editor->installEventFilter(this);
        else editor->removeEventFilter(this);
    }

    Q_INVOKABLE QString toString(const int combination) {
        return QKeySequence(QKeyCombination::fromCombined(combination)).toString(QKeySequence::PortableText);
    }

    Q_INVOKABLE QString nativeText(const QString &sequence) const {
        return QKeySequence::fromString(sequence, QKeySequence::PortableText).toString(QKeySequence::NativeText);
    }

    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        return QObject::eventFilter(watched, event);
    }
};

#endif //UNICOMM_KEYSEQUENCE_H
