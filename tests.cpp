#include "mainwindow.h"
#include <QtTest>
#include <QtWidgets>

class WindowTests : public QObject {
    Q_OBJECT

    MainWindow window;
    QLineEdit* search = window.findChild<QLineEdit*>("Search");
    QLineEdit* found = window.findChild<QLineEdit*>("Found");
    QTableView* results = window.findChild<QTableView*>();

    QPushButton* button(QString title)
    {
        for (auto* b : window.findChildren<QPushButton*>()) {
            if (b->text() == title) {
                return b;
            }
        }
        qFatal("Missing button");
    }

    void lookup()
    {
        QTimer::singleShot(0, [] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box);
            box->button(QMessageBox::Yes)->click();
        });
        button("Lookup")->click();
    }

private slots:
    void initTestCase()
    {
        window.show();
        QApplication::processEvents();
        int height = results->height();
        window.resize(900, 720);
        QApplication::processEvents();
        QVERIFY(results->height() > height);
    }

    void cleanup()
    {
        button("Done")->click();
    }

    void fixedSlots()
    {
        QTest::keyClicks(search, "REPMUCOT");
        found->selectAll();
        QTest::keyClicks(found, "C");
        QCOMPARE(found->text(), "C.......");
        QTest::keyClicks(found, "om/puter");
        QCOMPARE(found->text(), "COM/PUTER");
        found->setSelection(1, 4);
        QTest::keyClick(found, Qt::Key_Delete);
        QCOMPARE(found->text(), "C...UTER");
        found->selectAll();
        QTest::keyClick(found, Qt::Key_Backspace);
        QCOMPARE(found->text(), "........");
        QTest::keyClicks(found, "com/puter");
        found->setCursorPosition(4);
        QTest::keyClick(found, Qt::Key_Backspace);
        QCOMPARE(found->text(), "COMPUTER");
    }

    void upperCase()
    {
        QTest::keyClicks(search, "repMucot");
        QCOMPARE(search->text(), "REPMUCOT");
        found->selectAll();
        found->insert("com/puter");
        QCOMPARE(found->text(), "COM/PUTER");
        found->selectAll();
        found->insert("c");
        QCOMPARE(found->text().remove('/').size(), 8);
    }

    void anagram()
    {
        QTest::keyClicks(search, "LISTEN");
        QCOMPARE(found->text(), "......");
        QTest::keyClicks(found, "S");
        QCOMPARE(found->text(), "S.....");
        lookup();
        auto* model = results->model();
        QVERIFY(model->match(model->index(0, 0), Qt::DisplayRole, "silent", 1, Qt::MatchExactly)
                    .size());
        button("Define")->click();
        QCOMPARE(model->columnCount(), 2);
        search->setText("LISTTT");
        lookup();
        QCOMPARE(model->rowCount(), 0);
        QCOMPARE(model->columnCount(), 1);
    }

    void definitions()
    {
        QTest::keyClicks(found, "A..E");
        lookup();
        auto* model = results->model();
        auto matches
            = model->match(model->index(0, 0), Qt::DisplayRole, "able", 1, Qt::MatchExactly);
        QVERIFY(!matches.isEmpty());
        int row = matches.first().row();
        button("Define")->click();
        QApplication::processEvents();
        QVERIFY(results->columnWidth(0) < results->columnWidth(1));
        QCOMPARE(model->index(row, 0).data().toString(), "able");
        QVERIFY(model->index(row, 1).data().toString().contains("necessary means"));
    }

    void phrase()
    {
        QTest::keyClicks(found, "ice/5");
        QCOMPARE(found->text(), "ICE/.....");
        lookup();
        auto* model = results->model();
        QVERIFY(model->match(model->index(0, 0), Qt::DisplayRole, "ice cream", 1, Qt::MatchExactly)
                    .size());
        found->setText("ice.cream");
        lookup();
        QVERIFY(!model->match(model->index(0, 0), Qt::DisplayRole, "ice cream", 1, Qt::MatchExactly)
                     .size());
    }

    void correctJumbleLetter()
    {
        QTest::keyClicks(search, "REPMUCOT");
        button("Jumble")->click();
        QTest::keyClicks(found, "COM");
        QVERIFY(!results->isVisible());
        QTest::keyClicks(found, "Z");
        QVERIFY(results->isVisible());
        QCOMPARE(
            results->model()->index(0, 0).data().toString(),
            "The search letters do not contain enough of Z");
        QTest::keyClick(found, Qt::Key_Backspace);
        QCOMPARE(found->text(), "COM.....");
        QVERIFY(!results->isVisible());
    }

    void tools()
    {
        search->setText("silent");
        button("Reverse")->click();
        QCOMPARE(results->model()->index(0, 0).data().toString(), "TNELIS");
        button("Regular")->click();
        QVERIFY(results->model()->index(0, 0).data().toString().contains("SLN"));
        button("Jumble")->click();
        QVERIFY(!results->isVisible());
        button("Thesaurus")->click();
        auto* filter = window.findChild<QLineEdit*>("Filter");
        QVERIFY(results->model()->rowCount() > 1);
        filter->setText("^calm$");
        QCOMPARE(results->model()->rowCount(), 1);
        filter->clear();
        QVERIFY(results->model()->rowCount() > 1);
    }

    void session()
    {
        search->setText("silent");
        window.findChild<QLineEdit*>("Clue")->setText("1A");
        button("Save")->click();
        button("New")->click();
        QVERIFY(search->text().isEmpty());
        QTimer::singleShot(0, [] {
            auto* dialog = qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
            QVERIFY(dialog);
            dialog->accept();
        });
        button("Load")->click();
        QCOMPARE(search->text(), "SILENT");
        button("Done")->click();
        QVERIFY(!button("Load")->isEnabled());
    }
};

QTEST_MAIN(WindowTests)
#include "tests.moc"
