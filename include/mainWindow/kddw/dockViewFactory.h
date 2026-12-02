#ifndef UNICOMM_DOCKVIEWFACTORY_H
#define UNICOMM_DOCKVIEWFACTORY_H

#include <kddockwidgets/qtwidgets/ViewFactory.h>
#include <QString>

KDDockWidgets::Core::DockWidget *dockWidgetFactory(const QString &uniqueName);

class DockViewFactory final : public KDDockWidgets::QtWidgets::ViewFactory {
    Q_OBJECT

public:
    explicit DockViewFactory() = default;

    KDDockWidgets::Core::View *createStack(KDDockWidgets::Core::Stack *controller, KDDockWidgets::Core::View *parent) const override;

    KDDockWidgets::Core::View *createTabBar(KDDockWidgets::Core::TabBar *controller, KDDockWidgets::Core::View *parent) const override;

    KDDockWidgets::Core::View *createSeparator(KDDockWidgets::Core::Separator *controller, KDDockWidgets::Core::View *parent = nullptr) const override;

    // [[nodiscard]] QString classicIndicatorsPath() const override;
};

#endif //UNICOMM_DOCKVIEWFACTORY_H
