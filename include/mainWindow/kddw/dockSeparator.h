#ifndef UNICOMM_DOCKSEPARATOR_H
#define UNICOMM_DOCKSEPARATOR_H

#include <kddockwidgets/qtwidgets/Separator.h>

class DockSeparator final : public KDDockWidgets::QtWidgets::Separator {
public:
    explicit DockSeparator(KDDockWidgets::Core::Separator *controller, KDDockWidgets::Core::View *parent);

    ~DockSeparator() override = default;

protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif //UNICOMM_DOCKSEPARATOR_H
