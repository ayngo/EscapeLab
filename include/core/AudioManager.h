#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QHash>
#include <QObject>
#include <QString>

class QSoundEffect;

class AudioManager : public QObject
{
    Q_OBJECT
public:
    static AudioManager *instance();
    void playMusic(const QString &sceneId);
    void playEffect(const QString &effectId);

private:
    explicit AudioManager(QObject *parent);
    QHash<QString, QSoundEffect *> m_music;
    QHash<QString, QSoundEffect *> m_effects;
    QSoundEffect *m_currentMusic = nullptr;
};

#endif // AUDIOMANAGER_H
