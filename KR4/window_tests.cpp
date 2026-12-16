#include "mainwindow.h"
#include <QPushButton>
#include <QPlainTextEdit>
#include <QtTest>

class WindowTests : public QObject {
    Q_OBJECT
private slots:
    void flight()
    {
        MainWindow window;
        window.show();
        auto button = [&](const char* name) { return window.findChild<QPushButton*>(name); };
        QVERIFY(!button("takeoff")->isEnabled());
        QVERIFY(!button("arm")->isEnabled());
        button("startAll")->click();
        QTRY_VERIFY(button("step")->isEnabled());
        button("step")->click();
        auto log = window.findChild<QPlainTextEdit*>();
        QTRY_VERIFY_WITH_TIMEOUT(log->toPlainText().contains("Установление"), 7000);
        button("step")->click();
        QTRY_VERIFY(button("step")->text().contains("100"));
        button("toggle")->click();
        QTRY_VERIFY(!button("land")->isEnabled());
    }
};
QTEST_MAIN(WindowTests)
#include "window_tests.moc"
