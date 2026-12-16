#include "core/AudioManager.h"

#include <QApplication>
#include <QSoundEffect>
#include <QUrl>

AudioManager *AudioManager::instance()
{
    static AudioManager *audio = new AudioManager(qApp);
    return audio;
}

AudioManager::AudioManager(QObject *parent) : QObject(parent)
{
    for (const QString &id : {QStringLiteral("classroom"), QStringLiteral("hallway"),
                              QStringLiteral("lab"), QStringLiteral("exit")}) {
        auto *sound = new QSoundEffect(this);
        sound->setSource(QUrl(QStringLiteral("qrc:/assets/audio/%1.wav").arg(id)));
        sound->setLoopCount(QSoundEffect::Infinite);
        sound->setVolume(0.20f);
        m_music.insert(id, sound);
    }

    for (const QString &id : {QStringLiteral("click"), QStringLiteral("pickup"),
                              QStringLiteral("door"), QStringLiteral("error"),
                              QStringLiteral("success"), QStringLiteral("ending")}) {
        auto *sound = new QSoundEffect(this);
        sound->setSource(QUrl(QStringLiteral("qrc:/assets/audio/%1.wav").arg(id)));
        sound->setVolume(0.42f);
        m_effects.insert(id, sound);
    }
}

void AudioManager::playMusic(const QString &sceneId)
{
    QSoundEffect *next = m_music.value(sceneId, nullptr);
    if (!next || next == m_currentMusic)
        return;
    if (m_currentMusic)
        m_currentMusic->stop();
    m_currentMusic = next;
    next->play();
}

void AudioManager::playEffect(const QString &effectId)
{
    if (QSoundEffect *sound = m_effects.value(effectId, nullptr)) {
        sound->stop();
        sound->play();
    }
}
