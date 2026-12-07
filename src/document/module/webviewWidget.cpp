#include "document/module/webviewWidget.h"

#include <QColor>
#include <QDebug>
#include <QJsonDocument>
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

class WebviewWidget::ControllerHandler final : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,
                                               public ICoreWebView2NavigationStartingEventHandler,
                                               public ICoreWebView2NavigationCompletedEventHandler,
                                               public ICoreWebView2WebMessageReceivedEventHandler {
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
        } else if (iid == IID_ICoreWebView2NavigationStartingEventHandler) {
            *object = static_cast<ICoreWebView2NavigationStartingEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2NavigationCompletedEventHandler) {
            *object = static_cast<ICoreWebView2NavigationCompletedEventHandler *>(this);
        } else if (iid == IID_ICoreWebView2WebMessageReceivedEventHandler) {
            *object = static_cast<ICoreWebView2WebMessageReceivedEventHandler *>(this);
        } else {
            *object = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller *controller) override {
        if (!m_widget) {
            if (controller) controller->Close();
            return S_OK;
        }
        m_widget->m_controllerPending = false;
        if (FAILED(result) || !controller) {
            qWarning("WebView2 controller unavailable (HRESULT 0x%08lx)", static_cast<unsigned long>(result));
            return S_OK;
        }
        if (const auto hr = controller->get_CoreWebView2(&m_widget->m_webView); FAILED(hr)) {
            controller->Close();
            qWarning("WebView2 get_CoreWebView2 failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
            return S_OK;
        }
        controller->AddRef();
        m_widget->m_controller = controller;
        const auto theme = g_globalManager->themeGet();
        ICoreWebView2_13 *webView13{};
        if (SUCCEEDED(m_widget->m_webView->QueryInterface(IID_ICoreWebView2_13, reinterpret_cast<void **>(&webView13)))) {
            ICoreWebView2Profile *profile{};
            if (SUCCEEDED(webView13->get_Profile(&profile))) {
                const auto colorScheme = theme["mode"].toInt() == Theme::Light
                                             ? COREWEBVIEW2_PREFERRED_COLOR_SCHEME_LIGHT
                                             : COREWEBVIEW2_PREFERRED_COLOR_SCHEME_DARK;
                profile->put_PreferredColorScheme(colorScheme);
                profile->Release();
            }
            webView13->Release();
        }

        ICoreWebView2Controller2 *controller2{};
        if (SUCCEEDED(controller->QueryInterface(IID_ICoreWebView2Controller2, reinterpret_cast<void **>(&controller2)))) {
            const QColor background(theme["general"].toObject()["back"].toString());
            const COREWEBVIEW2_COLOR color{
                255,
                static_cast<BYTE>(background.red()),
                static_cast<BYTE>(background.green()),
                static_cast<BYTE>(background.blue())
            };
            controller2->put_DefaultBackgroundColor(color);
            controller2->Release();
        }

        ICoreWebView2_3 *webView3{};
        if (SUCCEEDED(m_widget->m_webView->QueryInterface(IID_ICoreWebView2_3, reinterpret_cast<void **>(&webView3)))) {
            const auto path = (QCoreApplication::applicationDirPath() + "/javascript").toStdWString();
            webView3->SetVirtualHostNameToFolderMapping(L"unicomm", path.c_str(), COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW);
            webView3->Release();
        }

        m_widget->_resize();
        QTimer::singleShot(0, m_widget, [widget = m_widget] {
            for (auto *ancestor = widget->parentWidget(); ancestor; ancestor = ancestor->parentWidget()) ancestor->update();
        });
        EventRegistrationToken token{};
        m_widget->m_webView->add_NavigationCompleted(this, &token);
        m_widget->m_webView->add_WebMessageReceived(this, &token);
        emit m_widget->controllerCreated();
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *, ICoreWebView2NavigationStartingEventArgs *args) override {
        BOOL userInitiated{};
        if (!m_widget || FAILED(args->get_IsUserInitiated(&userInitiated)) || !userInitiated) return S_OK;
        LPWSTR uri{};
        if (FAILED(args->get_Uri(&uri))) return S_OK;
        const QUrl url(QString::fromWCharArray(uri));
        CoTaskMemFree(uri);
        const auto hr = args->put_Cancel(TRUE);
        if (SUCCEEDED(hr)) emit m_widget->navigationIntercepted(url);
        return hr;
    }

    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *args) override {
        BOOL success{};
        if (m_widget && SUCCEEDED(args->get_IsSuccess(&success))) emit m_widget->navigationCompleted(success);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2 *, ICoreWebView2WebMessageReceivedEventArgs *args) override {
        LPWSTR json{};
        if (!m_widget || FAILED(args->get_WebMessageAsJson(&json))) return S_OK;
        const auto document = QJsonDocument::fromJson(QString::fromWCharArray(json).toUtf8());
        CoTaskMemFree(json);
        if (document.isObject()) emit m_widget->webMessageReceived(document.object());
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

void WebviewWidget::navigate(const QUrl &uri) const {
    if (!m_webView) return;

    const auto hr = m_webView->Navigate(uri.toString().toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 Navigate failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::navigateToString(const QString &htmlContent) const {
    if (!m_webView) return;

    const auto hr = m_webView->NavigateToString(htmlContent.toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 NavigateToString failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::navigationIntercept() const {
    if (!m_webView) return;
    EventRegistrationToken token{};
    const auto hr = m_webView->add_NavigationStarting(m_handler, &token);
    if (FAILED(hr))
        qWarning("WebView2 add_NavigationStarting failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

void WebviewWidget::postWebMessageAsString(const QString &webMessageAsString) const {
    if (!m_webView) return;

    const auto hr = m_webView->PostWebMessageAsString(webMessageAsString.toStdWString().c_str());
    if (FAILED(hr))
        qWarning("WebView2 PostWebMessageAsString failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
}

bool WebviewWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_host && event->type() == QEvent::Resize) _resize();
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
    if (m_service->statusGet() != WebviewService::Status::Running) return;

    m_controllerPending = true;
    const auto hr = m_service->environmentGet()->CreateCoreWebView2Controller(reinterpret_cast<HWND>(m_host->winId()), m_handler);
    if (FAILED(hr)) {
        m_controllerPending = false;
        qWarning("WebView2 CreateCoreWebView2Controller failed (HRESULT 0x%08lx)", static_cast<unsigned long>(hr));
    }
}

void WebviewWidget::_resize() const {
    if (!m_controller) return;

    RECT bounds{};
    if (GetClientRect(reinterpret_cast<HWND>(m_host->winId()), &bounds)) m_controller->put_Bounds(bounds);
}
