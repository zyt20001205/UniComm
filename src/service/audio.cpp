#include "service/audio.h"

#include <QEventLoop>
#include <QTextToSpeech>

void AudioService::speak(const QString &text) {
    QTextToSpeech tts;
    if (tts.engine().isEmpty() || text.isEmpty()) return;
    // tts.setLocale(QLocale::English);
    tts.setLocale(QLocale::Chinese);
    tts.setRate(0.3);
    tts.setVolume(1.0);
    QEventLoop loop;
    connect(&tts, &QTextToSpeech::stateChanged, [&](const QTextToSpeech::State state) { if (state == QTextToSpeech::Ready) loop.quit(); });
    tts.say(text);
    loop.exec();
}

