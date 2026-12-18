#ifndef UNICOMM_PDFWIDGET_H
#define UNICOMM_PDFWIDGET_H

#include "documentWidget.h"

class QPdfDocument;
class QQuickWidget;

class PdfWidget final : public DocumentWidget {
    Q_OBJECT

public:
    explicit PdfWidget(const QUrl &documentUrl, QWidget *parent = nullptr);

    void frontendInit() override;

    [[nodiscard]] QString textGet(int page) const;

private:
    QQuickWidget *m_pdfWidget{};
    QPdfDocument *m_doc{};
};

#endif //UNICOMM_PDFWIDGET_H
