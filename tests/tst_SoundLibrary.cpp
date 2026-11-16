// tst_SoundLibrary.cpp: Unit tests for SoundLibrary.
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "SoundLibrary.hpp"

class TestSoundLibrary : public QObject
{
    Q_OBJECT
private slots:
    void displayNames();
    void scansSortsAndMerges();
    void refreshNotifiesOnlyOnChange();
};

static void touch(const QString &path)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("x");
}

void TestSoundLibrary::displayNames()
{
    QCOMPARE(SoundLibrary::displayName(QStringLiteral("regen-1.ogg")), QStringLiteral("Rain 1"));
    QCOMPARE(SoundLibrary::displayName(QStringLiteral("gewitter.ogg")),
             QStringLiteral("Thunderstorm"));
    QCOMPARE(SoundLibrary::displayName(QStringLiteral("regennacht.ogg")),
             QStringLiteral("Rainy night"));
    QCOMPARE(SoundLibrary::displayName(QStringLiteral("dark_rainy_night.mp3")),
             QStringLiteral("Dark rainy night"));
    QCOMPARE(SoundLibrary::displayName(QStringLiteral("a.b.wav")), QStringLiteral("A.b"));
}

void TestSoundLibrary::scansSortsAndMerges()
{
    QTemporaryDir bundled, user;
    QVERIFY(bundled.isValid() && user.isValid());
    touch(bundled.filePath(QStringLiteral("regen-10.ogg")));
    touch(bundled.filePath(QStringLiteral("regen-2.ogg")));
    touch(bundled.filePath(QStringLiteral("notes.txt"))); // not audio
    touch(user.filePath(QStringLiteral("regen-2.ogg")));  // duplicate: bundled wins
    touch(user.filePath(QStringLiteral("Meer.mp3")));

    SoundLibrary lib({bundled.path(), user.path(), QStringLiteral("/does/not/exist")});
    const QVariantList s = lib.sounds();
    QStringList files;
    for (const QVariant &v : s)
        files << v.toMap().value(QStringLiteral("file")).toString();
    // natural order: "Meer" < "regen-2" < "regen-10", txt skipped, duplicate once
    QCOMPARE(files, (QStringList{QStringLiteral("Meer.mp3"), QStringLiteral("regen-2.ogg"),
                                 QStringLiteral("regen-10.ogg")}));
    QVERIFY(s.at(1)
                .toMap()
                .value(QStringLiteral("url"))
                .toString()
                .startsWith(QStringLiteral("file://")));
    QVERIFY(s.at(1).toMap().value(QStringLiteral("url")).toString().contains(bundled.path()));
    QCOMPARE(s.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Meer"));
}

void TestSoundLibrary::refreshNotifiesOnlyOnChange()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    SoundLibrary lib({dir.path()});
    QCOMPARE(lib.sounds().size(), 0);
    QSignalSpy spy(&lib, &SoundLibrary::soundsChanged);
    lib.refresh();
    QCOMPARE(spy.count(), 0);
    touch(dir.filePath(QStringLiteral("a.ogg")));
    lib.refresh();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(lib.sounds().size(), 1);
}

QTEST_GUILESS_MAIN(TestSoundLibrary)
#include "tst_SoundLibrary.moc"
