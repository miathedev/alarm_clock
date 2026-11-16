// tst_LayoutService.cpp: Unit tests for LayoutService.
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include "LayoutService.hpp"

/**
 * Unit tests for LayoutService (persisted visibility of the start-page
 * widgets, see FlowWidget.qml / WidgetPicker.qml).
 * Run: cmake --preset default && ctest --preset default --output-on-failure
 */
class TestLayoutService : public QObject
{
    Q_OBJECT

private slots:
    void defaults();
    void persistsAcrossInstances();
    void signalOnlyOnChange();
    void corruptedFileStartsEmpty();
    void storageDirCreated();
    void settings();
};

void TestLayoutService::defaults()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    LayoutService layout(dir.filePath(QStringLiteral("layout.json")));
    QVERIFY(layout.isWidgetVisible(QStringLiteral("clock")));
    QVERIFY(!layout.isWidgetVisible(QStringLiteral("radio"), false));
}

void TestLayoutService::persistsAcrossInstances()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("layout.json"));
    {
        LayoutService layout(path);
        layout.setWidgetVisible(QStringLiteral("radio"), true);
        layout.setWidgetVisible(QStringLiteral("clock"), false);
    }
    QFile f(path);
    QVERIFY(f.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    QCOMPARE(root.value(QStringLiteral("visibility"))
                 .toObject()
                 .value(QStringLiteral("clock"))
                 .toBool(true),
             false);

    LayoutService again(path); // == app restart
    QVERIFY(again.isWidgetVisible(QStringLiteral("radio"), false));
    QVERIFY(!again.isWidgetVisible(QStringLiteral("clock")));
}

void TestLayoutService::signalOnlyOnChange()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    LayoutService layout(dir.filePath(QStringLiteral("layout.json")));
    QSignalSpy spy(&layout, &LayoutService::widgetVisibleChanged);
    layout.setWidgetVisible(QStringLiteral("radio"), true);
    layout.setWidgetVisible(QStringLiteral("radio"), true); // no change -> no signal
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toString(), QStringLiteral("radio"));
    QCOMPARE(spy.first().at(1).toBool(), true);
}

void TestLayoutService::corruptedFileStartsEmpty()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("layout.json"));
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write("{ this is not json");
    f.close();

    LayoutService layout(path);                            // must not crash
    QVERIFY(QFile::exists(path + QStringLiteral(".bak"))); // corrupt file preserved
    QVERIFY(layout.isWidgetVisible(QStringLiteral("clock")));
    layout.setWidgetVisible(QStringLiteral("clock"), false); // recovers on save
    LayoutService layout2(path);
    QVERIFY(!layout2.isWidgetVisible(QStringLiteral("clock")));
}

void TestLayoutService::storageDirCreated()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("nested/dir/layout.json"));
    LayoutService layout(path);
    layout.setWidgetVisible(QStringLiteral("clock"), false);
    QVERIFY(QFile::exists(path));
}

void TestLayoutService::settings()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("layout.json"));
    {
        LayoutService layout(path);
        QCOMPARE(
            layout
                .widgetSetting(QStringLiteral("rss"), QStringLiteral("url"), QStringLiteral("dflt"))
                .toString(),
            QStringLiteral("dflt"));
        QSignalSpy spy(&layout, &LayoutService::widgetSettingChanged);
        layout.setWidgetSetting(QStringLiteral("rss"), QStringLiteral("url"),
                                QStringLiteral("https://e.org/f"));
        layout.setWidgetSetting(QStringLiteral("rss"), QStringLiteral("url"),
                                QStringLiteral("https://e.org/f"));
        QCOMPARE(spy.count(), 1); // unchanged value -> no signal
        QVariantMap st;
        st[QStringLiteral("name")] = QStringLiteral("X");
        layout.setWidgetSetting(QStringLiteral("radio"), QStringLiteral("stations"),
                                QVariantList{st});
    }
    LayoutService again(path);
    QCOMPARE(again.widgetSetting(QStringLiteral("rss"), QStringLiteral("url")).toString(),
             QStringLiteral("https://e.org/f"));
    const QVariantList l =
        again.widgetSetting(QStringLiteral("radio"), QStringLiteral("stations")).toList();
    QCOMPARE(l.size(), 1);
    QCOMPARE(l[0].toMap().value(QStringLiteral("name")).toString(), QStringLiteral("X"));
}

QTEST_MAIN(TestLayoutService)
#include "tst_LayoutService.moc"
