#include <QtTest/QtTest>
#include <QComboBox>
#include <QCheckBox>
#include "MainWindow.h"
#include "LineNumberedEdit.h"
#include "VariablesDialog.h"

class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void testVariablesDialog() {
        QMap<QString, VariableInfo> variables;
        variables.insert("radius", {5.5, "Radius"});
        QMap<QString, VariableInfo> constants;
        constants.insert("pi", {3.141592653589793, "Pi"});

        VariablesDialog dialog(variables, constants);
        QTest::qWait(50);

    }

    void testKeepOutputBehavior() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();
        QCheckBox *keepOutput = mainWindow.findChild<QCheckBox*>();
        QVERIFY(keepOutput != nullptr);

        input->setPlainText("pi");
        mainWindow.evaluateExpressions();
        QCOMPARE(output->toPlainText(), "3.1415927");

        keepOutput->setChecked(true);
        input->setPlainText("e");
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains("3.1415927"));
        QVERIFY(output->toPlainText().contains("2.7182818"));

        keepOutput->setChecked(false);
        mainWindow.evaluateExpressions();
        QCOMPARE(output->toPlainText(), "2.7182818");
    }

    void testPrecisionComboBox() {
        MainWindow mainWindow;
        mainWindow.show();

        QComboBox *combo = mainWindow.findChild<QComboBox*>();
        QVERIFY(combo != nullptr);

        QCOMPARE(combo->count(), 4);
        QCOMPARE(combo->itemText(0), "4");
        QCOMPARE(combo->itemText(1), "8");
        QCOMPARE(combo->itemText(2), "12");
        QCOMPARE(combo->itemText(3), "full");
        QCOMPARE(combo->currentText(), "8");

        LineNumberedEdit *inputEdit = mainWindow.inputEdit();
        LineNumberedEdit *outputEdit = mainWindow.outputEdit();
        QVERIFY(inputEdit != nullptr);
        QVERIFY(outputEdit != nullptr);

        inputEdit->setPlainText("pi");
        QCOMPARE(inputEdit->toPlainText(), "pi");

        mainWindow.evaluateExpressions();

        QString out8 = outputEdit->toPlainText();
        QCOMPARE(out8, "3.1415927");

        // Test precision 4
        combo->setCurrentText("4");
        QString out4 = outputEdit->toPlainText();
        QCOMPARE(out4, "3.142");

        // Test precision full
        combo->setCurrentText("full");
        QString outFull = outputEdit->toPlainText();
        QCOMPARE(outFull, "3.1415926535897931");
    }
};

QTEST_MAIN(TestMainWindow)
#include "TestMainWindow.moc"
