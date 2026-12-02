#ifndef UNICOMM_DOCKTABBAR_H
#define UNICOMM_DOCKTABBAR_H

#include <kddockwidgets/qtwidgets/TabBar.h>

class DockTabBar final : public KDDockWidgets::QtWidgets::TabBar {
public:
    explicit DockTabBar(KDDockWidgets::Core::TabBar *controller, QWidget *parent);

    ~DockTabBar() override = default;

    void insertDockWidget(int index, KDDockWidgets::Core::DockWidget *dock, const QIcon &icon, const QString &title) override;

protected:
    bool event(QEvent *event) override;

    [[nodiscard]] QSize tabSizeHint(int index) const override;

    void initStyleOption(QStyleOptionTab *option, int index) const override;

private:
    int m_index = -1;
};

#endif //UNICOMM_DOCKTABBAR_H
