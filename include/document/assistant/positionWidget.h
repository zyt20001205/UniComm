#ifndef UNICOMM_POSITIONWIDGET_H
#define UNICOMM_POSITIONWIDGET_H

#include <QObject>
#include <QUrl>

#include "types/scintillaType.h"

class QTimer;

class PositionWidget final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool visible MEMBER m_visible NOTIFY visibleChanged)

public:
    explicit PositionWidget(QObject *parent = nullptr);

    ~PositionWidget() override;

    void frontendInit();

    [[nodiscard]] bool isVisible() const { return m_visible; }

    void positionShow(const QUrl &documentUrl, const Utf16Index &index);

    void positionHide();

    void textReplace();

signals:
    void visibleChanged();

    void showPosition();

    void hidePosition();

    void setPosition(const QPoint &position, const QString &text);

    void setText(const QUrl &documentUrl, const Utf16TextEdit &edit);

private:
    void positionUpdate();

    QObject *m_popup{};
    bool m_visible{};
    QString m_text{};
    QUrl m_documentUrl{};
    Utf16Index m_index{};
    QTimer *m_timer{};
};

#endif //UNICOMM_POSITIONWIDGET_H
