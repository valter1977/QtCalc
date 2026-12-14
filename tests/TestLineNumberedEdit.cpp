#include <QtTest/QtTest>
#include <QKeyEvent>
#include "LineNumberedEdit.h"

class TestLineNumberedEdit : public QObject {
    Q_OBJECT

private slots:
    void testCharacterSequenceCycling() {
        LineNumberedEdit edit;
        edit.setPlainText("b");
        QTextCursor cursor = edit.textCursor();
        cursor.movePosition(QTextCursor::End);
        edit.setTextCursor(cursor);

        // b -> β
        QKeyEvent event1(QEvent::KeyPress, Qt::Key_G, Qt::ControlModifier);
        QCoreApplication::sendEvent(&edit, &event1);
        QCOMPARE(edit.toPlainText(), "β");

        // β -> б
        QKeyEvent event2(QEvent::KeyPress, Qt::Key_G, Qt::ControlModifier);
        QCoreApplication::sendEvent(&edit, &event2);
        QCOMPARE(edit.toPlainText(), "б");

        // б -> b
        QKeyEvent event3(QEvent::KeyPress, Qt::Key_G, Qt::ControlModifier);
        QCoreApplication::sendEvent(&edit, &event3);
        QCOMPARE(edit.toPlainText(), "b");
    }

    void testAssignmentOperatorInsertion() {
        LineNumberedEdit edit;
        edit.setPlainText("x\t   2");
        QTextCursor cursor = edit.textCursor();
        cursor.setPosition(1);
        edit.setTextCursor(cursor);

        QKeyEvent event(QEvent::KeyPress, Qt::Key_Colon, Qt::ShiftModifier, QStringLiteral(":"));
        QCoreApplication::sendEvent(&edit, &event);
        QCOMPARE(edit.toPlainText(), "x := 2");
        QCOMPARE(edit.textCursor().position(), 5);
    }

    void testReadonlyDisablesCurrentLineHighlight() {
        LineNumberedEdit edit;
        edit.setPlainText("first\nsecond");
        QCOMPARE(edit.extraSelections().size(), 1);

        edit.setReadOnly(true);
        QCOMPARE(edit.extraSelections().size(), 0);

        edit.setPlainText("updated");
        QCOMPARE(edit.extraSelections().size(), 0);

        edit.setReadOnly(false);
        QCOMPARE(edit.extraSelections().size(), 1);
    }

    void testOtherCharactersAndReadOnly() {
        // Read-only editor should not transform
        LineNumberedEdit readOnlyEdit;
        readOnlyEdit.setReadOnly(true);
        readOnlyEdit.setPlainText("b");
        QTextCursor cursor = readOnlyEdit.textCursor();
        cursor.movePosition(QTextCursor::End);
        readOnlyEdit.setTextCursor(cursor);

        QKeyEvent event(QEvent::KeyPress, Qt::Key_G, Qt::ControlModifier);
        QCoreApplication::sendEvent(&readOnlyEdit, &event);
        QCOMPARE(readOnlyEdit.toPlainText(), "b"); // unchanged

        // A configured sequence character should cycle to the next symbol.
        LineNumberedEdit edit;
        edit.setPlainText("x");
        cursor = edit.textCursor();
        cursor.movePosition(QTextCursor::End);
        edit.setTextCursor(cursor);

        QCoreApplication::sendEvent(&edit, &event);
        QCOMPARE(edit.toPlainText(), QStringLiteral("ξ"));
    }
};

QTEST_MAIN(TestLineNumberedEdit)
#include "TestLineNumberedEdit.moc"
