#ifndef UNICOMM_UI_WEB_H
#define UNICOMM_UI_WEB_H

#include <QPointer>

#include "api/ui/page.h"

class DocumentPage;

struct WebOptions {
    bool lan{};
    quint16 port{};
};

class UiWeb final : public UiPage {
    Q_OBJECT

public:
    using UiPage::UiPage;

    void open(const WebOptions &options);

    void close() const;

private:
    QPointer<DocumentPage> m_page{};
};

#endif //UNICOMM_UI_WEB_H
