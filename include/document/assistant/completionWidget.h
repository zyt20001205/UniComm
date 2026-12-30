#ifndef UNICOMM_COMPLETIONWIDGET_H
#define UNICOMM_COMPLETIONWIDGET_H

#include <QFont>
#include <QFuture>
#include <QJsonObject>
#include <QObject>
#include <QSizeF>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include "types/scintillaType.h"

class PreviewWidget;

class CompletionWidget final : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("CompletionWidget is created by C++.")
    Q_PROPERTY(QVariantList model READ modelGet NOTIFY modelChanged)
    Q_PROPERTY(QFont font MEMBER m_font NOTIFY fontChanged)
    Q_PROPERTY(bool visible MEMBER m_visible)
    Q_PROPERTY(qreal rowHeight READ rowHeightGet NOTIFY sizesChanged)
    Q_PROPERTY(QSizeF contentSize READ contentSizeGet NOTIFY sizesChanged)

public:
    explicit CompletionWidget(QObject *parent = nullptr);

    ~CompletionWidget() override;

    void frontendInit();

    [[nodiscard]] QVariantList modelGet() const {
        return m_model;
    }

    [[nodiscard]] qreal rowHeightGet() const {
        return m_rowHeight;
    }

    [[nodiscard]] QSizeF contentSizeGet() const {
        return m_contentSize;
    }

    void fontSet(const QString &family, qreal pointSize);

    [[nodiscard]] bool isVisible() const { return m_visible; }

    void show(const QUrl &documentUrl, const QPoint &position, const Utf16IndexRange &range, const QString &prefix, const QJsonArray &items);

    Q_INVOKABLE void hide();

    void prev() const { QMetaObject::invokeMethod(m_popup, "prev"); }

    void next() const { QMetaObject::invokeMethod(m_popup, "next"); }

    void accept() const { QMetaObject::invokeMethod(m_popup, "accept"); }

    Q_INVOKABLE void accept(int index);

    Q_INVOKABLE void previewRequest(int index, const QPointF &position);

    Q_INVOKABLE void previewHide();

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void fontChanged();

    void modelChanged();

    void sizesChanged();

    void insertSnippet(const QUrl &documentUrl, const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits);

    void hideSignature();

    void showPosition(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestCompletionResolve(const QUrl &documentUrl, const QJsonObject &item);

private:
    void previewShow(const QJsonObject &result, const QPointF &position) const;

    static void candidateAppend(QVariantList &model, const QJsonObject &item, const QString &prefix, bool resolve = true);

    void snippetInsert(const Utf16TextEdit &snippetEdit, const QJsonArray &additionalEdits);

    void sizesRefresh();

    QObject *m_popup{};
    PreviewWidget *m_preview{};
    bool m_visible{};
    QUrl m_documentUrl{};
    Utf16IndexRange m_range{};
    quint64 m_resolveId{};
    QVariantList m_model{};
    QFont m_font{};
    qreal m_rowHeight{28};
    QSizeF m_contentSize{0, 0};

    enum CompletionMode {
        Full,
        Simple
    };
};

#endif //UNICOMM_COMPLETIONWIDGET_H
