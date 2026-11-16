// SoundService.cpp: Looping audio playback (implementation).
#include "SoundService.hpp"

#include <QAudioOutput>
#include <QMediaPlayer>

SoundService::SoundService(QObject *parent) : QObject(parent)
{
    m_audio = new QAudioOutput(this);
    m_audio->setVolume(m_volume);

    m_player = new QMediaPlayer(this);
    m_player->setAudioOutput(m_audio);
    m_player->setLoops(QMediaPlayer::Infinite); // play until stop()

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, &SoundService::playingChanged);
    connect(m_player, &QMediaPlayer::sourceChanged, this, &SoundService::sourceChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this,
            [this](QMediaPlayer::Error, const QString &errorString) { emit error(errorString); });
}

bool SoundService::play(const QUrl &source)
{
    if (source.isEmpty() || !source.isValid()) {
        emit error(tr("SoundService: empty or invalid source"));
        return false;
    }

    // Be forgiving with plain local paths ("/app/sound.mp3" has no scheme):
    // everything without a scheme and not qrc is treated as a local file.
    const QUrl effective =
        (source.scheme().isEmpty() && !source.toString().startsWith(QLatin1String("qrc:")))
            ? QUrl::fromLocalFile(source.toString(QUrl::PreferLocalFile))
            : source;

    m_player->setSource(effective);
    m_player->play();
    return true;
}

void SoundService::stop()
{
    m_player->stop();
}

bool SoundService::isPlaying() const
{
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

QUrl SoundService::source() const
{
    return m_player->source();
}

float SoundService::volume() const
{
    return m_volume;
}

void SoundService::setVolume(float volume)
{
    const float clamped = qBound(0.0f, volume, 1.0f);
    if (qFuzzyCompare(clamped, m_volume))
        return;
    m_volume = clamped;
    m_audio->setVolume(m_volume);
    emit volumeChanged();
}
