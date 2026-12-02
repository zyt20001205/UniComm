#ifndef UNICOMM_DOCKSTACK_H
#define UNICOMM_DOCKSTACK_H

#include <kddockwidgets/qtwidgets/Stack.h>

class DockStack final : public KDDockWidgets::QtWidgets::Stack {
public:
    explicit DockStack(KDDockWidgets::Core::Stack *controller, QWidget *parent);

    ~DockStack() override = default;

protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif //UNICOMM_DOCKSTACK_H
