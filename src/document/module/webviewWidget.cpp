#include "document/module/webviewWidget.h"

#include <QColor>
#include <QTimer>
#include <QVBoxLayout>

#include <atomic>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <WebView2.h>

#include "globals.h"
#include "core/globalManager.h"
#include "service/serviceModule.h"
#include "service/webviewService.h"

class WebviewWidget::ControllerHandler final : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler {
public:
    explicit ControllerHandler(WebviewWidget *widget) : m_widget(widget) {
    }

    void detach() {
        m_widget = nullptr;
    }

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++m_refs;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        const auto refs = --m_refs;
        if (!refs) delete this;
        return refs;
    }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void **object) override {
        if (!object) return E_POINTER;
        if (iid == IID_IUnknown || iid == IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler) {
            *object = static_cast<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *>(this);
            AddRef();
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }

    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller *controller) override {
        if (!m_widget) {
            if (controller) controller->Close();
            return S_OK;
        }
        m_widget->m_controllerPending = false;
        if (FAILED(result) || !controller) {
            emit m_widget->errorOccurred("Failed to create WebView2 controller");
            return S_OK;
        }
        if (FAILED(controller->get_CoreWebView2(&m_widget->m_webView))) {
            controller->Close();
            emit m_widget->errorOccurred("Failed to get WebView2");
            return S_OK;
        }
        controller->AddRef();
        m_widget->m_controller = controller;
        m_widget->themeApply();

        ICoreWebView2_28 *webView28{};
        if (SUCCEEDED(m_widget->m_webView->QueryInterface(IID_ICoreWebView2_28, reinterpret_cast<void **>(&webView28)))) {
            const auto path = (QCoreApplication::applicationDirPath() + "/javascript").toStdWString();
            webView28->SetVirtualHostNameToFolderMapping(L"unicomm", path.c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
            webView28->Release();
        }

        m_widget->resizeWebView();
        QTimer::singleShot(0, m_widget, [widget = m_widget] {
            for (auto *ancestor = widget->parentWidget(); ancestor; ancestor = ancestor->parentWidget()) ancestor->update();
        });
        if (!m_widget->m_pendingHtml.isEmpty()) m_widget->navigateToString(m_widget->m_pendingHtml);
        else if (!m_widget->m_pendingUrl.isEmpty()) m_widget->navigate(m_widget->m_pendingUrl);
        return S_OK;
    }

private:
    std::atomic<ULONG> m_refs{1};
    WebviewWidget *m_widget;
};

// public
WebviewWidget::WebviewWidget(QWidget *parent)
    : QWidget(parent),
      m_host(new QWidget(this)),
      m_service(g_globalManager->serviceModuleGet()->webviewServiceGet()),
      m_handler(new ControllerHandler(this)) {
    // Isolate the native HWND so Qt does not make the surrounding splitter's children native.
    m_host->setAttribute(Qt::WA_DontCreateNativeAncestors);
    m_host->setAttribute(Qt::WA_NativeWindow);
    m_host->installEventFilter(this);
    auto *layout = new QVBoxLayout(this); // NOLINT
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_host);
    setFocusPolicy(Qt::StrongFocus);

    connect(m_service.data(), &BaseService::changeStatus, this, &WebviewWidget::ensureCreated);
}

WebviewWidget::~WebviewWidget() {
    m_handler->detach();
    m_handler->Release();
    if (m_controller) m_controller->Close();
    if (m_webView) m_webView->Release();
    if (m_controller) m_controller->Release();
}

void WebviewWidget::navigate(const QUrl &url) {
    m_pendingHtml.clear();
    m_pendingUrl = url.toString();
    ensureCreated();
    if (!m_webView) return;

    const auto hr = m_webView->Navigate(m_pendingUrl.toStdWString().c_str());
    if (FAILED(hr)) emit errorOccurred("Failed to navigate");
}

void WebviewWidget::navigateToString(const QString &html) {
    m_pendingUrl.clear();
    m_pendingHtml = html;
    ensureCreated();
    if (!m_webView) return;

    const auto hr = m_webView->NavigateToString(m_pendingHtml.toStdWString().c_str());
    if (FAILED(hr)) emit errorOccurred("Failed to render HTML");
}

bool WebviewWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_host && event->type() == QEvent::Resize) resizeWebView();
    return QWidget::eventFilter(watched, event);
}

// protected
void WebviewWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    QTimer::singleShot(0, this, &WebviewWidget::ensureCreated);
}

// private
void WebviewWidget::ensureCreated() {
    if (m_webView || m_controllerPending || !isVisible() || !m_service) return;
    switch (m_service->statusGet()) {
        case WebviewService::Status::Running: break;
        case WebviewService::Status::Error:
            emit errorOccurred(m_service->detailGet());
            return;
        default: return;
    }

    m_controllerPending = true;
    const auto hr = m_service->environmentGet()->CreateCoreWebView2Controller(reinterpret_cast<HWND>(m_host->winId()), m_handler);
    if (FAILED(hr)) {
        m_controllerPending = false;
        emit errorOccurred("Failed to request WebView2 controller");
    }
}

void WebviewWidget::resizeWebView() const {
    if (!m_controller) return;

    RECT bounds{};
    if (GetClientRect(reinterpret_cast<HWND>(m_host->winId()), &bounds)) m_controller->put_Bounds(bounds);
}

void WebviewWidget::themeApply() const {
    if (!g_globalManager || !m_controller || !m_webView) return;

    ICoreWebView2_13 *webView13{};
    if (SUCCEEDED(m_webView->QueryInterface(IID_ICoreWebView2_13, reinterpret_cast<void **>(&webView13)))) {
        ICoreWebView2Profile *profile{};
        if (SUCCEEDED(webView13->get_Profile(&profile))) {
            const auto colorScheme = g_globalManager->themeGet()["mode"].toInt() == Theme::Light
                                         ? COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT
                                         : COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK;
            profile->put_PreferredColorScheme(colorScheme);
            profile->Release();
        }
        webView13->Release();
    }

    ICoreWebView2Controller2 *controller2{};
    if (SUCCEEDED(m_controller->QueryInterface(IID_ICoreWebView2Controller2, reinterpret_cast<void **>(&controller2)))) {
        const QColor background(g_globalManager->themeGet()["general"].toObject()["back"].toString());
        const COREWEBVIEW2_COLOR color{
            255,
            static_cast<BYTE>(background.red()),
            static_cast<BYTE>(background.green()),
            static_cast<BYTE>(background.blue())
        };
        controller2->put_DefaultBackgroundColor(color);
        controller2->Release();
    }
}
