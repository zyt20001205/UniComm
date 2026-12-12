#ifndef UNICOMM_UI_QML_H
#define UNICOMM_UI_QML_H

#include <QPointer>

#include "api/ui/page.h"

class DocumentPage;

class UiQml final : public UiPage {
    Q_OBJECT

public:
    using UiPage::UiPage;

    void open();

    void close() const;

    void set(const std::string &name, const sol::object &value) const;

private:
    QPointer<DocumentPage> m_page{};
};

#endif //UNICOMM_UI_QML_H
