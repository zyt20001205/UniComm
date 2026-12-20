#ifndef UNICOMM_CODEASSISTANT_H
#define UNICOMM_CODEASSISTANT_H

#include <QFuture>
#include <QJsonObject>
#include <QObject>

#include "types/scintillaType.h"

class CompletionWidget;
class DwellWidget;
class NavigationWidget;
class PositionWidget;
class SearchWindow;
class SignatureWidget;

class CodeAssistant final: public QObject {
    Q_OBJECT

public:
    explicit CodeAssistant(QWidget *parent = nullptr);

    ~CodeAssistant() override = default;

    void frontendInit() const;

    void fontSet(const QString &family, qreal pointSize) const;

    void completionShow(const QUrl &documentUrl, const QPoint &position, const Utf16IndexRange &range, const QString &prefix, const QJsonArray &items) const;

    void completionHide() const;

    void diagnosticShow(const QUrl &documentUrl, const QPoint &position, const QString &message) const;

    void hoverShow(const QUrl &documentUrl, const QJsonValue &contents) const;

    void dwellHide() const;

    void navigationShow(const QPoint &position, const QJsonArray &navigations) const;

    void searchShow() const;

    void signatureShow(const QPoint &position, const QJsonObject &result) const;

    bool eventFilter(QObject *watched, QEvent *event) override;

signals:
    void setIndex(const QUrl &documentUrl, const Utf16Index &index);

    void setText(const QUrl &documentUrl, const Utf16TextEdit &edit);

    void insertSnippet(const QUrl &documentUrl, const Utf16TextEdit &snippetEdit, const QList<Utf16TextEdit> &additionalEdits);

    void addMarker(const QUrl &documentUrl, ScintillaMarker::Value type, int line, int time);

    void insertIndicator(const QUrl &documentUrl, ScintillaIndicator::Value type, const Utf16IndexRange &range, int time);

    void recordNavigation(const QUrl &documentUrl, const Utf16Index &index);

    QFuture<QJsonObject> requestCompletionResolve(const QUrl &documentUrl, const QJsonObject &item);

private:
    CompletionWidget *m_completionWidget{};
    DwellWidget *m_dwellWidget{};
    NavigationWidget *m_navigationWidget{};
    PositionWidget *m_positionWidget{};
    SearchWindow *m_searchWindow{};
    SignatureWidget *m_signatureWidget{};
};

#endif //UNICOMM_CODEASSISTANT_H
