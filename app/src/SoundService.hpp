// SoundService.hpp: Looping audio playback.
#pragma once

#include <QObject>
#include <QUrl>

class QAudioOutput;
class QMediaPlayer;

/**
 * Plays ANY audio resource in a loop until stop() is called.
 *
 * "Any resource" = any QUrl: local files (plain path or file://...), Qt
 * resources (qrc:/sounds/...), or network streams (http(s)://... - internet
 * radio works as soon as the container has network access and the codecs,
 * see the FFmpeg/PulseAudio setup in deploy/Dockerfile).
 *
 * Separation of concerns: this service knows NOTHING about AlarmService (and
 * vice versa). The only intended bridge is the alarm callback - wire it in
 * the composition root (main.cpp / QML): connect AlarmService::alarmTriggered
 * to SoundService::play with the alarm's soundSource, and connect the stop
 * button of the UI to SoundService::stop.
 *
 * Playback runs through QMediaPlayer (Qt Multimedia). Async problems (missing
 * codec, unreachable stream, no audio device) are reported via error().
 */
class SoundService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool playing READ isPlaying NOTIFY playingChanged)
    Q_PROPERTY(QUrl source READ source NOTIFY sourceChanged)
    Q_PROPERTY(float volume READ volume WRITE setVolume NOTIFY volumeChanged)

public:
    explicit SoundService(QObject *parent = nullptr);

    /// Start looping `source` (replaces a running playback).
    /// A plain local path without scheme is treated as a local file.
    /// Returns false only for an empty/invalid source, playback errors are
    /// reported asynchronously via error().
    Q_INVOKABLE bool play(const QUrl &source);

    /// Stop playback (loop ends). Safe to call when not playing.
    Q_INVOKABLE void stop();

    bool isPlaying() const;
    QUrl source() const;

    float volume() const;
    void setVolume(float volume); // clamped to 0.0 ... 1.0

signals:
    void playingChanged();
    void sourceChanged();
    void volumeChanged();
    /// Async playback problem (codec missing, stream unreachable, ...).
    void error(const QString &message);

private:
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;
    float m_volume = 1.0f;
};
