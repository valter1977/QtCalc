#include <QtTest/QtTest>
#include <QAction>
#include <QComboBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFontDatabase>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTimer>
#include <QToolBar>
#include <QTranslator>
#include <QHeaderView>
#include <QTableWidget>
#include <QToolButton>
#include <QTemporaryFile>
#include "MainWindow.h"
#include "AboutDialog.h"
#include "LineNumberedEdit.h"
#include "SettingsDialog.h"
#include "EditorSettings.h"
#include "VariablesDialog.h"
#include "FunctionsDialog.h"
#include "PlotDialog.h"
#include "qcustomplot.h"

class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName(QStringLiteral("QtCalcTests"));
        QCoreApplication::setApplicationName(QStringLiteral("QtCalcTests"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath());
    }

    void cleanupTestCase() {
        QSettings settings;
        settings.clear();
        settings.sync();
    }

    void testAboutActionDisplaysMetadata() {
        MainWindow mainWindow;
        QAction *aboutAction = nullptr;
        for (QAction *action : mainWindow.findChildren<QAction *>()) {
            if (action->text() == QStringLiteral("About")) {
                aboutAction = action;
                break;
            }
        }
        QVERIFY(aboutAction != nullptr);

        QTimer::singleShot(0, []() {
            auto *dialog = qobject_cast<AboutDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog != nullptr);
            QCOMPARE(dialog->windowTitle(), QStringLiteral("About QtCalc"));

            QLabel *iconLabel = dialog->findChild<QLabel *>(QStringLiteral("aboutIconLabel"));
            QLabel *nameLabel = dialog->findChild<QLabel *>(QStringLiteral("applicationNameLabel"));
            QLabel *versionLabel = dialog->findChild<QLabel *>(QStringLiteral("versionLabel"));
            QLabel *copyrightLabel = dialog->findChild<QLabel *>(QStringLiteral("copyrightLabel"));
            QLabel *licenseLabel = dialog->findChild<QLabel *>(QStringLiteral("licenseLabel"));
            QLabel *homepageLabel = dialog->findChild<QLabel *>(QStringLiteral("homepageLabel"));
            QVERIFY(iconLabel != nullptr);
            QVERIFY(nameLabel != nullptr);
            QVERIFY(versionLabel != nullptr);
            QVERIFY(copyrightLabel != nullptr);
            QVERIFY(licenseLabel != nullptr);
            QVERIFY(homepageLabel != nullptr);
            QVERIFY(!iconLabel->pixmap().isNull());
            QCOMPARE(nameLabel->text(), QStringLiteral("QtCalc"));
            QCOMPARE(versionLabel->text(), QStringLiteral("Version 1.0.0"));
            QCOMPARE(copyrightLabel->text(), QStringLiteral("Copyright (c) 2026 Valter Kiisk"));
            QCOMPARE(licenseLabel->text(), QStringLiteral("License: MIT"));
            QVERIFY(homepageLabel->text().contains(QStringLiteral("https://github.com/valter1977/QtCalc")));
            QVERIFY(homepageLabel->openExternalLinks());
            dialog->accept();
        });
        aboutAction->trigger();
    }

    void testCustomSettingsApplyToBothEditors() {
        struct RestoreSettings {
            EditorSettings settings;
            ~RestoreSettings() { settings.save(); }
        } restore{EditorSettings::load()};

        EditorSettings customSettings = restore.settings;
        customSettings.useSystemFont = false;
        customSettings.fontFamily = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
        customSettings.fontSize = 17;
        customSettings.useSystemColors = false;
        customSettings.backgroundColor = QColor("#112233");
        customSettings.textColor = QColor("#aabbcc");
        customSettings.useSystemHighlightColors = false;
        customSettings.currentLineBackgroundColor = QColor("#334455");
        customSettings.currentLineTextColor = QColor("#ddeeff");
        QVERIFY(customSettings.save());

        MainWindow mainWindow;
        for (LineNumberedEdit *edit : {mainWindow.inputEdit(), mainWindow.outputEdit()}) {
            QCOMPARE(edit->font().pointSize(), 17);
            QCOMPARE(edit->palette().color(QPalette::Base), customSettings.backgroundColor);
            QCOMPARE(edit->palette().color(QPalette::Text), customSettings.textColor);
            edit->setPlainText(QStringLiteral("test"));
            if (edit->isReadOnly()) {
                QCOMPARE(edit->extraSelections().size(), 0);
            } else {
                QCOMPARE(edit->extraSelections().size(), 1);
                QCOMPARE(edit->extraSelections().first().format.background().color(),
                         customSettings.currentLineBackgroundColor);
                QCOMPARE(edit->extraSelections().first().format.foreground().color(),
                         customSettings.currentLineTextColor);
            }
        }
        QCOMPARE(mainWindow.inputEdit()->font().family(), mainWindow.outputEdit()->font().family());
    }

    void testSettingsDialogSavesFontPreferences() {
        struct RestoreSettings {
            EditorSettings settings;
            ~RestoreSettings() { settings.save(); }
        } restore{EditorSettings::load()};

        MainWindow mainWindow;
        QToolBar *toolbar = mainWindow.findChild<QToolBar *>();
        QVERIFY(toolbar != nullptr);
        QAction *settingsAction = nullptr;
        for (QAction *action : toolbar->actions()) {
            if (action->text() == "Settings") {
                settingsAction = action;
                break;
            }
        }
        QVERIFY(settingsAction != nullptr);
        QVERIFY(!settingsAction->icon().isNull());

        SettingsDialog dialog(&mainWindow);
        QCheckBox *useSystemFont = dialog.findChild<QCheckBox *>("useSystemFontCheckBox");
        QSpinBox *fontSize = dialog.findChild<QSpinBox *>("fontSizeSpinBox");
        QVERIFY(useSystemFont != nullptr);
        QVERIFY(fontSize != nullptr);
        useSystemFont->setChecked(false);
        fontSize->setValue(17);
        dialog.accept();

        const EditorSettings savedSettings = EditorSettings::load();
        QVERIFY(!savedSettings.useSystemFont);
        QCOMPARE(savedSettings.fontSize, 17);
        mainWindow.inputEdit()->applySettings();
        mainWindow.outputEdit()->applySettings();
        QCOMPARE(mainWindow.inputEdit()->font().pointSize(), 17);
        QCOMPARE(mainWindow.outputEdit()->font().pointSize(), 17);
    }

    void testEstonianTranslationCatalogLoads() {
        QTranslator translator;
        QVERIFY(translator.load(QStringLiteral(":/i18n/qtcalc_et.qm")));
        QVERIFY(QCoreApplication::installTranslator(&translator));
        const QString translatedRun = QCoreApplication::translate("MainWindow", "Run");
        const QString translatedLanguage = QCoreApplication::translate("SettingsDialog", "Language:");
        const QString translatedAboutVersion = QCoreApplication::translate("AboutDialog", "Version %1");
        QCoreApplication::removeTranslator(&translator);

        QCOMPARE(translatedRun, QStringLiteral("Käivita"));
        QCOMPARE(translatedLanguage, QStringLiteral("Keel:"));
        QCOMPARE(translatedAboutVersion, QStringLiteral("Versioon %1"));
    }

    void testSettingsDialogSavesLanguagePreference() {
        SettingsDialog dialog;
        QComboBox *language = dialog.findChild<QComboBox *>("languageComboBox");
        QVERIFY(language != nullptr);
        QCOMPARE(language->count(), 2);
        QCOMPARE(language->itemData(language->findText("Estonian")).toString(), QStringLiteral("et"));

        language->setCurrentIndex(language->findData(QStringLiteral("et")));
        dialog.accept();

        QSettings settings;
        QCOMPARE(settings.value(QStringLiteral("language")).toString(), QStringLiteral("et"));
        settings.setValue(QStringLiteral("language"), QStringLiteral("en"));
    }

    void testFunctionsDialogToolbarAction() {
        MainWindow mainWindow;
        QAction *functionsAction = nullptr;
        for (QAction *action : mainWindow.findChildren<QAction *>()) {
            if (action->text() == QStringLiteral("Functions")) {
                functionsAction = action;
                break;
            }
        }
        QVERIFY(functionsAction != nullptr);

        QTimer::singleShot(0, []() {
            auto *dialog = qobject_cast<FunctionsDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog != nullptr);
            QTableWidget *table = dialog->functionsTable();
            QVERIFY(table != nullptr);
            QCOMPARE(table->columnCount(), 2);
            QCOMPARE(table->rowCount(), 28);
            QCOMPARE(table->horizontalHeaderItem(0)->text(), QStringLiteral("Call pattern"));
            QCOMPARE(table->horizontalHeaderItem(1)->text(), QStringLiteral("Description"));

            bool foundSqrt = false;
            bool foundAtan2 = false;
            for (int row = 0; row < table->rowCount(); ++row) {
                if (table->item(row, 0)->text() == QStringLiteral("sqrt(x)")) {
                    foundSqrt = !table->item(row, 1)->text().isEmpty();
                } else if (table->item(row, 0)->text() == QStringLiteral("atan2(y, x)")) {
                    foundAtan2 = !table->item(row, 1)->text().isEmpty();
                }
            }
            QVERIFY(foundSqrt);
            QVERIFY(foundAtan2);
            dialog->accept();
        });
        functionsAction->trigger();
    }

    void testVariablesDialog() {
        QMap<QString, VariableInfo> variables;
        variables.insert("alpha", {10.0, "First"});
        variables.insert("beta", {2.0, "Second"});
        QMap<QString, VariableInfo> constants;
        constants.insert("pi", {3.141592653589793, "Pi"});

        VariablesDialog dialog(variables, constants);
        QTableWidget *variablesTable = dialog.variablesTable();
        QTableWidget *constantsTable = dialog.constantsTable();
        QVERIFY(variablesTable != nullptr);
        QVERIFY(constantsTable != nullptr);
        QVERIFY(variablesTable->isSortingEnabled());
        QCOMPARE(variablesTable->selectionMode(), QAbstractItemView::NoSelection);
        QCOMPARE(constantsTable->selectionMode(), QAbstractItemView::NoSelection);
        dialog.show();
        QCoreApplication::processEvents();

        QTest::mouseClick(variablesTable->viewport(), Qt::LeftButton, Qt::NoModifier,
                          variablesTable->visualItemRect(variablesTable->item(0, 0)).center());
        QVERIFY(variablesTable->selectedItems().isEmpty());
        QTest::mouseClick(constantsTable->viewport(), Qt::LeftButton, Qt::NoModifier,
                          constantsTable->visualItemRect(constantsTable->item(0, 0)).center());
        QVERIFY(constantsTable->selectedItems().isEmpty());

        QHeaderView *header = variablesTable->horizontalHeader();
        const int valueColumn = 1;
        const int clickX = header->sectionPosition(valueColumn) + header->sectionSize(valueColumn) / 2;
        QTest::mouseClick(header->viewport(), Qt::LeftButton, Qt::NoModifier,
                          QPoint(clickX, header->height() / 2));

        QCOMPARE(variablesTable->item(0, valueColumn)->text(), QStringLiteral("2"));
        QCOMPARE(variablesTable->item(1, valueColumn)->text(), QStringLiteral("10"));
    }

    void testVariablesDialogClearDoesNotReevaluateScript() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();
        input->setPlainText(QStringLiteral("answer := 42\nanswer"));
        mainWindow.evaluateExpressions();
        const QString outputBeforeClear = output->toPlainText();

        QAction *variablesAction = nullptr;
        for (QAction *action : mainWindow.findChildren<QAction *>()) {
            if (action->text() == QStringLiteral("Variables")) {
                variablesAction = action;
                break;
            }
        }
        QVERIFY(variablesAction != nullptr);

        QTimer::singleShot(0, []() {
            auto *dialog = qobject_cast<VariablesDialog *>(QApplication::activeModalWidget());
            QVERIFY(dialog != nullptr);
            QPushButton *clearButton = nullptr;
            for (QPushButton *button : dialog->findChildren<QPushButton *>()) {
                if (button->text() == QStringLiteral("Clear Variables")) {
                    clearButton = button;
                    break;
                }
            }
            QVERIFY(clearButton != nullptr);
            clearButton->click();
            dialog->accept();
        });
        variablesAction->trigger();

        QCOMPARE(output->toPlainText(), outputBeforeClear);
        input->setPlainText(QStringLiteral("answer"));
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains(QStringLiteral("Undefined variable")));
    }

    void testResetActionClearsVariablesOnly() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();
        QToolBar *toolbar = mainWindow.findChild<QToolBar*>();
        QVERIFY(toolbar != nullptr);
        QAction *resetAction = nullptr;
        for (QAction *action : toolbar->actions()) {
            if (action->text() == "Reset") {
                resetAction = action;
                break;
            }
        }
        QVERIFY(resetAction != nullptr);
        QVERIFY(!resetAction->isEnabled());

        input->setPlainText("answer := 42\nanswer");
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains("42"));
        QVERIFY(resetAction->isEnabled());

        const QString inputBeforeReset = input->toPlainText();
        const QString outputBeforeReset = output->toPlainText();
        QTimer::singleShot(0, []() {
            auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(dialog != nullptr);
            QCOMPARE(dialog->text(), "Clear all variables?");
            dialog->button(QMessageBox::Yes)->click();
        });
        resetAction->trigger();

        QCOMPARE(input->toPlainText(), inputBeforeReset);
        QCOMPARE(output->toPlainText(), outputBeforeReset);
        QVERIFY(!resetAction->isEnabled());

        input->setPlainText("answer");
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains("Undefined variable"));
    }

    void testResetActionCanBeCancelled() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();
        input->setPlainText("answer := 42");
        mainWindow.evaluateExpressions();

        QToolBar *toolbar = mainWindow.findChild<QToolBar*>();
        QVERIFY(toolbar != nullptr);
        QAction *resetAction = nullptr;
        for (QAction *action : toolbar->actions()) {
            if (action->text() == "Reset") {
                resetAction = action;
                break;
            }
        }
        QVERIFY(resetAction != nullptr);
        QVERIFY(resetAction->isEnabled());

        QTimer::singleShot(0, []() {
            auto *dialog = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(dialog != nullptr);
            dialog->button(QMessageBox::No)->click();
        });
        resetAction->trigger();

        QVERIFY(resetAction->isEnabled());
        input->setPlainText("answer");
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains("42"));
        QVERIFY(resetAction->isEnabled());
    }

    void testComplexResultFormatting() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();
        QComboBox *precision = mainWindow.findChild<QComboBox *>();
        QVERIFY(input != nullptr);
        QVERIFY(output != nullptr);
        QVERIFY(precision != nullptr);

        input->setPlainText("1.23456789+2.3456789j");
        mainWindow.evaluateExpressions();
        QCOMPARE(output->toPlainText(), QStringLiteral("1.2345679+2.3456789j"));

        precision->setCurrentText(QStringLiteral("4"));
        QCOMPARE(output->toPlainText(), QStringLiteral("1.235+2.346j"));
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
        QCOMPARE(output->extraSelections().size(), 0);

        keepOutput->setChecked(true);
        input->setPlainText("e");
        mainWindow.evaluateExpressions();
        QVERIFY(output->toPlainText().contains("3.1415927"));
        QVERIFY(output->toPlainText().contains("2.7182818"));

        keepOutput->setChecked(false);
        mainWindow.evaluateExpressions();
        QCOMPARE(output->toPlainText(), "2.7182818");
    }

    void testCommentsAndEmptyLinesAreNotPrinted() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        LineNumberedEdit *output = mainWindow.outputEdit();

        input->setPlainText("# Heading\n\n   // Another comment\n2 + 3 # inline comment\n\t\n6 * 7 // inline comment");
        mainWindow.evaluateExpressions();

        QCOMPARE(output->toPlainText(), "5\n42");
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

    void testScriptLoadSaveButtonsAndUtf8() {
        MainWindow mainWindow;
        LineNumberedEdit *input = mainWindow.inputEdit();
        QVERIFY(input != nullptr);

        QList<QToolButton *> toolButtons = mainWindow.findChildren<QToolButton *>();
        bool foundOpen = false;
        bool foundSave = false;
        bool foundSample = false;
        for (QToolButton *btn : toolButtons) {
            if (btn->defaultAction()) {
                QString text = btn->defaultAction()->text();
                if (text == "Open") foundOpen = true;
                else if (text == "Save") foundSave = true;
                else if (text == "Example") foundSample = true;
            }
        }
        QVERIFY(foundOpen);
        QVERIFY(foundSave);
        QVERIFY(foundSample);

        QString testScript = QStringLiteral("# Test UTF-8 script\nπ := 3.14159\nübung := 42\nπ * übung");
        input->setPlainText(testScript);

        QTemporaryFile tempFile;
        QVERIFY(tempFile.open());
        QString tempFileName = tempFile.fileName();
        tempFile.close();

        mainWindow.saveScriptToFile(tempFileName);

        QFile rawFile(tempFileName);
        QVERIFY(rawFile.open(QIODevice::ReadOnly));
        QByteArray rawData = rawFile.readAll();
        rawFile.close();
        QVERIFY(rawData.contains("π"));
        QVERIFY(rawData.contains("übung"));

        input->clear();
        mainWindow.loadScriptFromFile(tempFileName);
        QCOMPARE(input->toPlainText(), testScript);
    }

    void testPlotToolbarActionAndDialogLifecycle() {
        MainWindow mainWindow;
        QAction *plotAction = nullptr;
        for (QAction *action : mainWindow.findChildren<QAction *>()) {
            if (action->text() == "Plotter") {
                plotAction = action;
                break;
            }
        }
        QVERIFY(plotAction != nullptr);

        LineNumberedEdit *input = mainWindow.inputEdit();
        input->setPlainText("plot(sin(x)+cos(x), x, 0, 10)");
        mainWindow.evaluateExpressions();

        PlotDialog *dialog = mainWindow.findChild<PlotDialog *>();
        QVERIFY(dialog != nullptr);

        plotAction->trigger();
        QVERIFY(dialog->isVisible());
        auto *plot = dialog->findChild<QCustomPlot *>();
        QVERIFY(plot != nullptr);
        QCOMPARE(plot->font(), input->font());

        dialog->move(120, 140);
        const QPoint originalPosition = dialog->pos();
        input->setPlainText("plot(sin(x), x, 0, 5)\nplot(cos(x), x, 0, 5)\npara sin(t), cos(t)");
        mainWindow.evaluateExpressions();
        QCOMPARE(dialog->pos(), originalPosition);
        QCOMPARE(plot->plottableCount(), 3);
        QCOMPARE(plot->graphCount(), 2);
        QVERIFY(plot->graph(0)->pen().color() != plot->graph(1)->pen().color());
        auto *curve = qobject_cast<QCPCurve *>(plot->plottable(2));
        QVERIFY(curve != nullptr);
        QVERIFY(curve->name().contains("sin(t)"));
        QCOMPARE(curve->data()->size(), 501);
        QVERIFY(qAbs(curve->data()->at(0)->key) < 1e-12);
        QCOMPARE(curve->data()->at(0)->value, 1.0);
        QVERIFY(qAbs(curve->data()->at(curve->data()->size() - 1)->key) < 1e-12);
        QCOMPARE(curve->data()->at(curve->data()->size() - 1)->value, 1.0);
        QCOMPARE(plot->xAxis->label(), QString("x"));
        QCOMPARE(plot->yAxis->label(), QString("y"));

        input->setPlainText("para sin(t), cos(t)\nplot sqrt(x)");
        mainWindow.evaluateExpressions();
        QCOMPARE(plot->plottableCount(), 2);
        auto *parametricCurve = qobject_cast<QCPCurve *>(plot->plottable(0));
        QVERIFY(parametricCurve != nullptr);
        QVERIFY(plot->graph(0)->pen().color() != parametricCurve->pen().color());

        dialog->close();
        QVERIFY(!dialog->isVisible());
        plotAction->trigger();
        QVERIFY(dialog->isVisible());
    }

    void testSaveButtonDisabledWhenInputEmpty() {
        MainWindow mainWindow;
        QAction *saveAction = nullptr;
        for (QAction *action : mainWindow.findChildren<QAction *>()) {
            if (action->text() == "Save") {
                saveAction = action;
                break;
            }
        }
        QVERIFY(saveAction != nullptr);

        QCOMPARE(mainWindow.inputEdit()->toPlainText(), QString());
        QVERIFY(!saveAction->isEnabled());

        mainWindow.inputEdit()->setPlainText("2 + 2");
        QVERIFY(saveAction->isEnabled());

        mainWindow.inputEdit()->clear();
        QVERIFY(!saveAction->isEnabled());
    }
};

QTEST_MAIN(TestMainWindow)
#include "TestMainWindow.moc"
