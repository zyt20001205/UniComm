#ifndef UNICOMM_CODEASSISTANT_H
#define UNICOMM_CODEASSISTANT_H

#include <QObject>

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

    [[nodiscard]] CompletionWidget *completionWidgetGet() const {
        return m_completionWidget;
    }

    [[nodiscard]] DwellWidget *dwellWidgetGet() const {
        return m_dwellWidget;
    }

    [[nodiscard]] NavigationWidget *navigationWidgetGet() const {
        return m_navigationWidget;
    }

    [[nodiscard]] PositionWidget *positionWidgetGet() const {
        return m_positionWidget;
    }

    [[nodiscard]] SearchWindow *searchWindowGet() const {
        return m_searchWindow;
    }

    [[nodiscard]] SignatureWidget *signatureWidgetGet() const {
        return m_signatureWidget;
    }

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    CompletionWidget *m_completionWidget{};
    DwellWidget *m_dwellWidget{};
    NavigationWidget *m_navigationWidget{};
    PositionWidget *m_positionWidget{};
    SearchWindow *m_searchWindow{};
    SignatureWidget *m_signatureWidget{};
};

#endif //UNICOMM_CODEASSISTANT_H
