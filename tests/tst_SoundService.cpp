// tst_SoundService.cpp: Unit tests for SoundService.
#include <QDataStream>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

#include <cmath>

#include "SoundService.hpp"

/**
 * Unit tests for SoundService.
 * Run: cmake --preset default && ctest --preset default --output-on-failure
 * (or the VS Code task "test: ctest (default)").
 *
 * Note: the CI/dev host has no audio device, so actual playback can fail
 * asynchronously (error() signal) - the tests assert the API contract
 * (accept/reject, source tracking, loop-until-stop semantics), not the
 * audible output.
 */
class TestSoundService : public QObject
{
    Q_OBJECT

private slots:
    void initialState();
    void playRejectsEmptySource();
    void volumeClamping();
    void playLocalFileAndStop();
    void playAcceptsStreamUrl();
    void playAcceptsQrcSource();
};

/// Write a tiny PCM WAV (8 kHz, mono, 16 bit, 0.25 s 440 Hz sine).
static bool writeTestWav(const QString &path)
{
    constexpr int sampleRate = 8000;
    constexpr int numSamples = sampleRate / 4;
    constexpr double pi = 3.14159265358979323846;

    QByteArray pcm;
    pcm.reserve(numSamples * 2);
    for (int i = 0; i < numSamples; ++i) {
        const double s = 0.6 * std::sin(2.0 * pi * 440.0 * i / sampleRate);
        const qint16 v = qint16(s * 32767.0);
        pcm.append(char(v & 0xff));
        pcm.append(char((v >> 8) & 0xff));
    }

    QByteArray header;
    QDataStream ds(&header, QIODevice::WriteOnly);
    ds.setByteOrder(QDataStream::LittleEndian);
    ds.writeRawData("RIFF", 4);
    ds << qint32(36 + pcm.size());
    ds.writeRawData("WAVE", 4);
    ds.writeRawData("fmt ", 4);
    ds << qint32(16) << qint16(1) << qint16(1) << qint32(sampleRate) << qint32(sampleRate * 2)
       << qint16(2) << qint16(16);
    ds.writeRawData("data", 4);
    ds << qint32(pcm.size());

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(header);
    f.write(pcm);
    return true;
}

void TestSoundService::initialState()
{
    SoundService svc;
    QVERIFY(!svc.isPlaying());
    QVERIFY(svc.source().isEmpty());
    QCOMPARE(svc.volume(), 1.0f);
}

void TestSoundService::playRejectsEmptySource()
{
    SoundService svc;
    QSignalSpy errSpy(&svc, &SoundService::error);

    QVERIFY(!svc.play(QUrl())); // empty -> rejected synchronously
    QCOMPARE(errSpy.count(), 1);
    QVERIFY(!svc.isPlaying());
    QVERIFY(svc.source().isEmpty()); // source untouched
}

void TestSoundService::volumeClamping()
{
    SoundService svc;
    QSignalSpy volSpy(&svc, &SoundService::volumeChanged);

    svc.setVolume(1.0f); // unchanged -> no signal
    QCOMPARE(volSpy.count(), 0);

    svc.setVolume(0.4f);
    QCOMPARE(svc.volume(), 0.4f);
    svc.setVolume(1.7f); // clamped to 1.0
    QCOMPARE(svc.volume(), 1.0f);
    svc.setVolume(-0.2f); // clamped to 0.0
    QCOMPARE(svc.volume(), 0.0f);
    svc.setVolume(0.0f); // unchanged again -> no signal
    QCOMPARE(volSpy.count(), 3);
}

void TestSoundService::playLocalFileAndStop()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString wavPath = dir.filePath(QStringLiteral("beep.wav"));
    QVERIFY(writeTestWav(wavPath));

    SoundService svc;
    QSignalSpy errSpy(&svc, &SoundService::error);

    const QUrl url = QUrl::fromLocalFile(wavPath);
    QVERIFY(svc.play(url));
    QCOMPARE(svc.source(), url);

    // A plain path without scheme is treated as a local file, too.
    QVERIFY(svc.play(wavPath));
    QCOMPARE(svc.source(), url);

    QTest::qWait(200); // let the backend start (or fail headless - see header note)
    svc.stop();        // loop ends here
    QVERIFY(!svc.isPlaying());
}

void TestSoundService::playAcceptsStreamUrl()
{
    SoundService svc;
    QSignalSpy errSpy(&svc, &SoundService::error);

    // Internet radio: any http(s) URL is accepted, unreachable hosts are
    // reported asynchronously via error(), not by the return value.
    const QUrl stream(QStringLiteral("https://example.invalid/radio.mp3"));
    QVERIFY(svc.play(stream));
    QCOMPARE(svc.source(), stream);

    QTest::qWait(100);
    svc.stop();
}

void TestSoundService::playAcceptsQrcSource()
{
    SoundService svc;
    // The default alarm sound must be embedded at exactly this qrc path -
    // the AlarmConfigureWidget "Default" button and deploy/Dockerfile rely on it.
    QVERIFY2(QFile::exists(QStringLiteral(":/sounds/alarm.wav")),
             "qrc:/sounds/alarm.wav missing - check qt_add_resources BASE in app/CMakeLists.txt");
    QVERIFY(svc.play(QUrl(QStringLiteral("qrc:/sounds/alarm.wav"))));
    QCOMPARE(svc.source(), QUrl(QStringLiteral("qrc:/sounds/alarm.wav")));
    svc.stop();
    QVERIFY(!svc.isPlaying());
}

QTEST_GUILESS_MAIN(TestSoundService)
#include "tst_SoundService.moc"
