#ifndef UNICOMM_BLANKPAGE_H
#define UNICOMM_BLANKPAGE_H

#include "documentPage.h"

class BlankPage final : public DocumentPage {
    Q_OBJECT

public:
    explicit BlankPage(const QUrl &documentUrl);
};

#endif //UNICOMM_BLANKPAGE_H
