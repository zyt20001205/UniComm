#ifndef UNICOMM_DOCUMENTPAGE_H
#define UNICOMM_DOCUMENTPAGE_H

#include <QtQmlIntegration/qqmlintegration.h>
#include <kddockwidgets/qtwidgets/views/DockWidget.h>

#include "document/module/documentWidget.h"

class DocumentPage final : public KDDockWidgets::QtWidgets::DockWidget {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("DocumentPage is created by C++.")

public:
    explicit DocumentPage(DocumentWidget *documentWidget);

    ~DocumentPage() override = default;

    [[nodiscard]] DocumentWidget *widgetGet() const { return m_documentWidget; }

    void widgetSet(DocumentWidget *documentWidget);

    [[nodiscard]] QUrl documentUrl() const { return m_documentUrl; }

    // public: file
    void pathDisambiguation();

    void closeApprove();

    void iconUpdate();

signals:
    void closeRequest(const QUrl &documentUrl);

    void closeDocument(const QUrl &documentUrl);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    const QUrl m_documentUrl;
    DocumentWidget *m_documentWidget{};
    bool m_closeApproved{};
};

#endif //UNICOMM_DOCUMENTPAGE_H
