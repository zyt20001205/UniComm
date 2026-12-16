#include "document/assistant/signatureWidget.h"

#include <QJsonArray>
#include <QQmlComponent>

#include "globals.h"
#include "core/globalManager.h"

// public
SignatureWidget::SignatureWidget(QObject *parent)
    : QObject(parent) {
}

SignatureWidget::~SignatureWidget() {
    delete m_popup;
}

void SignatureWidget::propertySet() {
    QQmlComponent component(g_globalManager->engineGet(), QUrl("qrc:/qml/document/assistant/signatureWidget.qml"));
    m_popup = component.createWithInitialProperties({{"signatureWidget", QVariant::fromValue(this)}});
    if (m_popup) m_popup->setParent(this);
    else qWarning().noquote() << component.errorString();
}

void SignatureWidget::fontSet(const QString &family, const qreal pointSize) {
    m_font.setFamily(family);
    m_font.setPointSizeF(pointSize);
    emit fontChanged();
}

void SignatureWidget::signatureShow(const QVariantHash &signatureSession, const QJsonObject &result) {
    const auto signatures = result["signatures"].toArray();
    if (signatures.isEmpty()) {
        signatureHide();
        return;
    }
    m_documentUrl = signatureSession["documentUrl"].toUrl();
    const auto general = g_globalManager->themeGet()["general"].toObject();
    int activeSignature = result["activeSignature"].toInt();
    if (activeSignature < 0 || activeSignature >= signatures.size()) activeSignature = 0;
    QString helpText{};
    for (int i = 0; i < signatures.size(); ++i) {
        const auto signature = signatures[i].toObject();
        const auto label = signature["label"].toString();
        const auto parameters = signature["parameters"].toArray();
        int activeParameter = signature["activeParameter"].toInt(result["activeParameter"].toInt());
        if (activeParameter < 0 || activeParameter >= parameters.size()) activeParameter = 0;
        QStringList labels;
        for (int index = 0; index < parameters.size(); ++index) {
            const auto parameterLabel = parameters[index]["label"];
            auto param = parameterLabel.toString();
            if (parameterLabel.isArray()) {
                const auto range = parameterLabel.toArray();
                if (range.size() != 2) continue;
                const int start = range[0].toInt(-1);
                const int end = range[1].toInt(-1);
                if (start < 0 || end < start || end > label.size()) continue;
                param = label.mid(start, end - start);
            }
            if (param.isEmpty()) continue;
            param = param.toHtmlEscaped();
            if (i == activeSignature && index == activeParameter) {
                param = QString("<span style='color: %1; font-weight: 600;'>%2</span>").arg(general["warningFore3"].toString(), param);
            }
            labels.append(param);
        }
        if (!helpText.isEmpty()) helpText += "<br>";
        helpText += QString("(%1)").arg(labels.join(", "));
    }
    if (m_text != helpText) {
        m_text = helpText;
        emit textChanged();
    }
    emit showSignature(signatureSession["position"].toPoint());
}

void SignatureWidget::signatureHide() {
    emit hideSignature();
    if (m_text.isEmpty()) return;
    m_text.clear();
    emit textChanged();
}

void SignatureWidget::signatureNext() {
    emit setTextSelected(m_documentUrl, ", ");
    emit addChar(m_documentUrl, ',');
}
