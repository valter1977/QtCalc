#include <QtTest/QtTest>
#include "Evaluator.h"
#include "ScriptEngine.h"

class TestEvaluator : public QObject {
    Q_OBJECT

private slots:
    void testBasicArithmetic() {
        Evaluator eval;
        
        // Addition & Subtraction
        QCOMPARE(eval.evaluateLine("2 + 3").value, 5.0);
        QCOMPARE(eval.evaluateLine("10 - 4").value, 6.0);
        QCOMPARE(eval.evaluateLine("2 + 3 * 4").value, 14.0); // precedence
        QCOMPARE(eval.evaluateLine("(2 + 3) * 4").value, 20.0); // parentheses

        // Multiplication & Division
        QCOMPARE(eval.evaluateLine("6 * 7").value, 42.0);
        QCOMPARE(eval.evaluateLine("20 / 4").value, 5.0);

        // Modulo
        QCOMPARE(eval.evaluateLine("10 % 3").value, 1.0);

        // Power (^ or **)
        QCOMPARE(eval.evaluateLine("2 ^ 3").value, 8.0);
        QCOMPARE(eval.evaluateLine("2 ** 3").value, 8.0);
        QCOMPARE(eval.evaluateLine("2^-2").value, 0.25);
        QCOMPARE(eval.evaluateLine("-2^2").value, -4.0);
    }

    void testConstants() {
        Evaluator eval;
        QCOMPARE(eval.evaluateLine("pi").value, 3.14159265358979323846);
        QCOMPARE(eval.evaluateLine("e").value, 2.71828182845904523536);
        QCOMPARE(eval.evaluateLine("g").value, 9.80665);
    }

    void testVariablesAndAssignment() {
        Evaluator eval;

        // Assignment
        EvalResult res1 = eval.evaluateLine("x := 10");
        QVERIFY(res1.success);
        QVERIFY(res1.isAssignment);
        QCOMPARE(res1.varName, "x");
        QCOMPARE(res1.value, 10.0);

        // Using variable
        EvalResult res2 = eval.evaluateLine("x * 2");
        QVERIFY(res2.success);
        QCOMPARE(res2.value, 20.0);

        // Assignment depending on variable
        EvalResult res3 = eval.evaluateLine("y := x + 5");
        QVERIFY(res3.success);
        QCOMPARE(res3.value, 15.0);
        QCOMPARE(eval.variables()["y"].value, 15.0);

        // Clear variables
        eval.clearVariables();
        QVERIFY(!eval.hasVariable("x"));
        QVERIFY(!eval.hasVariable("y"));

        // Built-in constants
        EvalResult res4 = eval.evaluateLine("me * qe^4 / (8 * h^2 * ε0^2) / eV");
        QVERIFY(res4.success);
        QCOMPARE(res4.value, 13.605693107737684);
    }

    void testMathematicalFunctions() {
        Evaluator eval;

        // sqrt, cbrt, abs
        QCOMPARE(eval.evaluateLine("sqrt(16)").value, 4.0);
        QCOMPARE(eval.evaluateLine("cbrt(27)").value, 3.0);
        QCOMPARE(eval.evaluateLine("abs(-5)").value, 5.0);

        // Trig
        QCOMPARE(eval.evaluateLine("sin(0)").value, 0.0);
        QCOMPARE(eval.evaluateLine("cos(0)").value, 1.0);
        QCOMPARE(eval.evaluateLine("tan(0)").value, 0.0);
        QCOMPARE(eval.evaluateLine("deg").value, 3.14159265358979323846 / 180.0);

        // Logarithms & Exp
        QCOMPARE(eval.evaluateLine("exp(0)").value, 1.0);
        QCOMPARE(eval.evaluateLine("log(e)").value, 1.0);
        QCOMPARE(eval.evaluateLine("ln(e)").value, 1.0);
        QCOMPARE(eval.evaluateLine("log10(100)").value, 2.0);
        QCOMPARE(eval.evaluateLine("log2(8)").value, 3.0);

        // Rounding
        QCOMPARE(eval.evaluateLine("floor(3.7)").value, 3.0);
        QCOMPARE(eval.evaluateLine("ceil(3.2)").value, 4.0);
        QCOMPARE(eval.evaluateLine("round(3.5)").value, 4.0);
        QCOMPARE(eval.evaluateLine("trunc(3.9)").value, 3.0);

        // Multi-argument functions
        QCOMPARE(eval.evaluateLine("min(3, 7)").value, 3.0);
        QCOMPARE(eval.evaluateLine("max(3, 7)").value, 7.0);
        QCOMPARE(eval.evaluateLine("pow(2, 4)").value, 16.0);
        QCOMPARE(eval.evaluateLine("hypot(3, 4)").value, 5.0);
        QCOMPARE(eval.evaluateLine("atan2(0, -1)").value, 3.14159265358979323846);
    }

    void testFunctionCatalogAndRegistration() {
        Evaluator eval;
        const auto &functions = eval.functions();
        QCOMPARE(functions.size(), 28);
        QCOMPARE(functions.value(QStringLiteral("sqrt")).callPattern(QStringLiteral("sqrt")), QStringLiteral("sqrt(x)"));
        QCOMPARE(functions.value(QStringLiteral("atan2")).callPattern(QStringLiteral("atan2")), QStringLiteral("atan2(y, x)"));
        for (auto it = functions.constBegin(); it != functions.constEnd(); ++it) {
            QVERIFY(!it.value().description.trimmed().isEmpty());
            QVERIFY(static_cast<bool>(it.value().implementation));
        }

        for (auto it = functions.constBegin(); it != functions.constEnd(); ++it) {
            const EvalResult assignment = eval.evaluateLine(it.key() + QStringLiteral(" := 1"));
            QVERIFY(!assignment.success);
            QVERIFY(!eval.hasVariable(it.key()));
        }

        eval.registerFunction(QStringLiteral("doubleIt"), {
            {QStringLiteral("value")},
            QStringLiteral("Doubles the input value."),
            [](const std::vector<double> &arguments) { return arguments[0] * 2.0; }
        });
        QCOMPARE(eval.evaluateLine(QStringLiteral("doubleIt(4)")).value, 8.0);
        QCOMPARE(eval.functions().value(QStringLiteral("doubleIt")).callPattern(QStringLiteral("doubleIt")),
                 QStringLiteral("doubleIt(value)"));
        QVERIFY(!eval.evaluateLine(QStringLiteral("doubleIt := 1")).success);
    }

    void testComplexNumbersAndPromotion() {
        Evaluator eval;

        EvalResult literal = eval.evaluateLine("2.35j");
        QVERIFY(literal.success);
        QVERIFY(!isReal(literal.numericValue));
        QCOMPARE(realPart(literal.numericValue), 0.0);
        QCOMPARE(imaginaryPart(literal.numericValue), 2.35);
        QCOMPARE(formatNumericValue(literal.numericValue, 4), QStringLiteral("2.35j"));

        EvalResult unit = eval.evaluateLine("1j * 2");
        QVERIFY(unit.success);
        QCOMPARE(imaginaryPart(unit.numericValue), 2.0);
        QCOMPARE(eval.evaluateLine("2 + 3j * 2").numericValue.index(), std::size_t(1));
        QVERIFY(!eval.evaluateLine("j").success);
        QVERIFY(eval.evaluateLine("j := 3").success);
        QCOMPARE(eval.evaluateLine("j * 2").value, 6.0);
        QVERIFY(qAbs(realPart(eval.evaluateLine("1 / 1j").numericValue)) < 1e-12);
        QVERIFY(qAbs(imaginaryPart(eval.evaluateLine("1 / 1j").numericValue) + 1.0) < 1e-12);

        const EvalResult root = eval.evaluateLine("sqrt(-1)");
        QVERIFY(root.success);
        QCOMPARE(formatNumericValue(root.numericValue, 6), QStringLiteral("1j"));
        const EvalResult power = eval.evaluateLine("(-1)^0.5");
        QVERIFY(power.success);
        QVERIFY(!isReal(power.numericValue));
        QVERIFY(qAbs(imaginaryPart(power.numericValue) - 1.0) < 1e-12);

        QCOMPARE(realPart(eval.evaluateLine("Re(4+3j)").numericValue), 4.0);
        QCOMPARE(realPart(eval.evaluateLine("Im(4+3j)").numericValue), 3.0);
        QCOMPARE(formatNumericValue(eval.evaluateLine("floor(2.9-3.1j)").numericValue, 5),
                 QStringLiteral("2-4j"));
        QVERIFY(!eval.evaluateLine("5j % 2j").success);
        QCOMPARE(formatNumericValue(eval.evaluateLine("5j % 2").numericValue, 5), QStringLiteral("1j"));
        QVERIFY(!eval.evaluateLine("min(1j, 2)").success);
        QVERIFY(!eval.evaluateLine("max(1, 2j)").success);

        const EvalResult assignment = eval.evaluateLine("z := 3-4j");
        QVERIFY(assignment.success);
        QVERIFY(!isReal(eval.variables().value(QStringLiteral("z")).numericValue));
        QCOMPARE(formatNumericValue(eval.evaluateLine("z").numericValue, 5), QStringLiteral("3-4j"));
        QCOMPARE(formatNumericValue(eval.evaluateLine("sqrt(-1) + 2.35j").numericValue, 4),
                 QStringLiteral("3.35j"));
    }

    void testCommentsAndBlankLines() {
        Evaluator eval;
        
        EvalResult r1 = eval.evaluateLine("");
        QVERIFY(r1.success);

        EvalResult r2 = eval.evaluateLine("# This is a comment");
        QVERIFY(r2.success);

        EvalResult r3 = eval.evaluateLine("// Another comment");
        QVERIFY(r3.success);

        EvalResult r4 = eval.evaluateLine("2 + 3 # inline comment");
        QVERIFY(r4.success);
        QCOMPARE(r4.value, 5.0);

        EvalResult r5 = eval.evaluateLine("4 * 5 // inline comment");
        QVERIFY(r5.success);
        QCOMPARE(r5.value, 20.0);
    }

    void testErrors() {
        Evaluator eval;

        // Division by zero (in C++, double division by zero results in inf/nan, but let's see what evaluator returns or throws if any)
        // Let's check domain errors:
        EvalResult r1 = eval.evaluateLine("sqrt(-1)");
        QVERIFY(r1.success);
        QVERIFY(!isReal(r1.numericValue));
        QCOMPARE(imaginaryPart(r1.numericValue), 1.0);

        EvalResult r2 = eval.evaluateLine("log(0)");
        QVERIFY(!r2.success);

        EvalResult r3 = eval.evaluateLine("asin(2)");
        QVERIFY(r3.success);
        QVERIFY(!isReal(r3.numericValue));

        EvalResult r4 = eval.evaluateLine("unknownFunc(5)");
        QVERIFY(!r4.success);

        EvalResult r5 = eval.evaluateLine("2 + * 3");
        QVERIFY(!r5.success);

        EvalResult oldAssignment = eval.evaluateLine("x = 10");
        QVERIFY(!oldAssignment.success);
        QVERIFY(!eval.hasVariable("x"));

        EvalResult r6 = eval.evaluateLine("(2 + 3");
        QVERIFY(!r6.success);
    }

    void testAdditionalSyntaxAndDomains() {
        Evaluator eval;

        QCOMPARE(eval.evaluateLine("-2 ^ 2").value, -4.0);
        QVERIFY(eval.evaluateLine("sqrt(abs(-16))").success);
        QVERIFY(!eval.evaluateLine("1 / 0").success);
        QVERIFY(!eval.evaluateLine("10 % 0").success);
        QVERIFY(eval.evaluateLine("1 / 1e-16").success);
        QCOMPARE(eval.evaluateLine("plot(sin(x), x, -1e308, 1e308)").success, false);
        EvalResult plotName = eval.evaluateLine("plot := 7");
        QVERIFY(plotName.success);
        QCOMPARE(eval.evaluateLine("plot").value, 7.0);
        QVERIFY(!eval.evaluateLine("exp(10000)").success);
        QVERIFY(!eval.evaluateLine("1e999").success);

        EvalResult constantAssignment = eval.evaluateLine("pi := 3");
        QVERIFY(constantAssignment.success);
        QCOMPARE(eval.evaluateLine("pi").value, 3.0);

        eval.clearVariables();
        QCOMPARE(eval.evaluateLine("pi").value, 3.14159265358979323846);
        QVERIFY(eval.evaluateLine("missing + 1").errorCategory == EvalErrorCategory::UndefinedName);
    }

    void testScriptEngine() {
        Evaluator eval;
        ScriptEngine engine(eval);
        ScriptResult result = engine.evaluate("# heading\nwidth := 4\nwidth * 2\n2 + * 3");

        QCOMPARE(result.lines.size(), 4);
        QCOMPARE(result.evaluatedLineCount, 3);
        QCOMPARE(result.errorCount, 1);
        QCOMPARE(result.lines[1].kind, ScriptLineKind::Assignment);
        QCOMPARE(result.lines[2].kind, ScriptLineKind::Expression);
        QCOMPARE(result.lines[2].value, 8.0);
    }

    void testScriptClearStatements() {
        Evaluator eval;
        eval.setVariable("radius", 4.7);
        eval.setVariable("area", 69.4);
        eval.setVariable("keep", 9.0);
        eval.setVariable("pi", 42.0);
        ScriptEngine engine(eval);

        const ScriptResult namedClear = engine.evaluate("clear radius, area\nkeep");
        QCOMPARE(namedClear.evaluatedLineCount, 2);
        QCOMPARE(namedClear.errorCount, 0);
        QCOMPARE(namedClear.lines[0].kind, ScriptLineKind::Clear);
        QCOMPARE(namedClear.lines[1].value, 9.0);
        QVERIFY(!eval.hasVariable("radius"));
        QVERIFY(!eval.hasVariable("area"));
        QVERIFY(eval.hasVariable("keep"));
        QVERIFY(eval.hasVariable("pi"));

        const ScriptResult clearAll = engine.evaluate("clear *\npi");
        QCOMPARE(clearAll.evaluatedLineCount, 2);
        QCOMPARE(clearAll.errorCount, 0);
        QCOMPARE(clearAll.lines[0].kind, ScriptLineKind::Clear);
        QVERIFY(!eval.hasVariable("keep"));
        QVERIFY(!eval.hasVariable("pi"));
        QCOMPARE(clearAll.lines[1].value, 3.14159265358979323846);

        eval.setVariable("preserved", 5.0);
        const EvalResult malformed = eval.evaluateLine("clear preserved,");
        QVERIFY(!malformed.success);
        QVERIFY(eval.hasVariable("preserved"));
        const EvalResult mixedWildcard = eval.evaluateLine("clear *, preserved");
        QVERIFY(!mixedWildcard.success);
        QVERIFY(eval.hasVariable("preserved"));
    }

    void testPlotStatements() {
        Evaluator eval;
        ScriptEngine engine(eval);

        ScriptResult result = engine.evaluate(
            "plot(sin(x)+cos(x), x, 0, pi)\n"
            "plot sin(t), t, 0, 2*pi\n"
            "plot sqrt(x), x, -1, 1");

        QCOMPARE(result.plots.size(), 3);
        QCOMPARE(result.errorCount, 0);
        QCOMPARE(result.lines.size(), 3);
        QCOMPARE(result.lines[0].kind, ScriptLineKind::Plot);
        QCOMPARE(result.lines[1].kind, ScriptLineKind::Plot);

        QCOMPARE(result.plots[0].variableName, QString("x"));
        QCOMPARE(result.plots[0].minimum, 0.0);
        QCOMPARE(result.plots[0].maximum, 3.14159265358979323846);
        QVERIFY(result.plots[0].points.size() == 501);
        QCOMPARE(result.plots[0].points.constFirst().x(), 0.0);
        QVERIFY(!eval.hasVariable("x"));

        QCOMPARE(result.plots[1].variableName, QString("t"));
        QVERIFY(!eval.hasVariable("t"));
    }

    void testPlotStatementRangesWithDefaultVariables() {
        Evaluator eval;
        ScriptEngine engine(eval);

        ScriptResult result = engine.evaluate(
            "plot sin(x), 0, 10\n"
            "para sin(t), cos(t), 0, 2*pi");
        QCOMPARE(result.errorCount, 0);
        QCOMPARE(result.plots.size(), 2);

        const double twoPi = 2.0 * 3.14159265358979323846;
        QCOMPARE(result.plots[0].variableName, QString("x"));
        QCOMPARE(result.plots[0].minimum, 0.0);
        QCOMPARE(result.plots[0].maximum, 10.0);
        QCOMPARE(result.plots[0].points.constFirst().x(), 0.0);
        QCOMPARE(result.plots[0].points.constLast().x(), 10.0);

        QCOMPARE(result.plots[1].variableName, QString("t"));
        QCOMPARE(result.plots[1].minimum, 0.0);
        QCOMPARE(result.plots[1].maximum, twoPi);
        QVERIFY(qAbs(result.plots[1].points.constFirst().x()) < 1e-12);
        QCOMPARE(result.plots[1].points.constFirst().y(), 1.0);
        QVERIFY(qAbs(result.plots[1].points.constLast().x()) < 1e-12);
        QCOMPARE(result.plots[1].points.constLast().y(), 1.0);
        QVERIFY(!eval.hasVariable("x"));
        QVERIFY(!eval.hasVariable("t"));
    }

    void testPlotStatementDefaults() {
        Evaluator eval;
        ScriptEngine engine(eval);

        ScriptResult result = engine.evaluate("plot x^2\nplot t^2, t");
        QCOMPARE(result.errorCount, 0);
        QCOMPARE(result.plots.size(), 2);

        QCOMPARE(result.plots[0].variableName, QString("x"));
        QCOMPARE(result.plots[0].minimum, -10.0);
        QCOMPARE(result.plots[0].maximum, 10.0);
        QCOMPARE(result.plots[0].points.constFirst().x(), -10.0);
        QCOMPARE(result.plots[0].points.constLast().x(), 10.0);

        QCOMPARE(result.plots[1].variableName, QString("t"));
        QCOMPARE(result.plots[1].minimum, -10.0);
        QCOMPARE(result.plots[1].maximum, 10.0);
        QCOMPARE(result.plots[1].points.constFirst().x(), -10.0);
        QCOMPARE(result.plots[1].points.constLast().x(), 10.0);
        QVERIFY(!eval.hasVariable("x"));
        QVERIFY(!eval.hasVariable("t"));
    }

    void testParametricPlotStatementsAndDefaults() {
        Evaluator eval;
        ScriptEngine engine(eval);
        eval.setVariable("t", 42.0, "Existing t");

        ScriptResult result = engine.evaluate(
            "para sin(t), cos(t), t, 0, 2*pi\n"
            "para t, t^2, t\n"
            "para t^2, t");
        QCOMPARE(result.errorCount, 0);
        QCOMPARE(result.plots.size(), 3);

        const double twoPi = 2.0 * 3.14159265358979323846;
        QCOMPARE(result.plots[0].variableName, QString("t"));
        QVERIFY(result.plots[0].isParametric);
        QCOMPARE(result.plots[0].minimum, 0.0);
        QCOMPARE(result.plots[0].maximum, twoPi);
        QCOMPARE(result.plots[0].points.size(), 501);
        QVERIFY(qAbs(result.plots[0].points.constFirst().x()) < 1e-12);
        QCOMPARE(result.plots[0].points.constFirst().y(), 1.0);
        QVERIFY(qAbs(result.plots[0].points.constLast().x()) < 1e-12);
        QCOMPARE(result.plots[0].points.constLast().y(), 1.0);

        QCOMPARE(result.plots[1].variableName, QString("t"));
        QCOMPARE(result.plots[1].minimum, 0.0);
        QCOMPARE(result.plots[1].maximum, twoPi);
        QVERIFY(qAbs(result.plots[1].points.constFirst().x()) < 1e-12);
        QVERIFY(qAbs(result.plots[1].points.constFirst().y()) < 1e-12);
        QVERIFY(qAbs(result.plots[1].points.constLast().x() - twoPi) < 1e-12);
        QVERIFY(qAbs(result.plots[1].points.constLast().y() - twoPi * twoPi) < 1e-12);

        QCOMPARE(result.plots[2].variableName, QString("t"));
        QCOMPARE(result.plots[2].minimum, 0.0);
        QCOMPARE(result.plots[2].maximum, twoPi);
        QVERIFY(qAbs(result.plots[2].points.constFirst().x()) < 1e-12);
        QVERIFY(qAbs(result.plots[2].points.constFirst().y()) < 1e-12);
        QVERIFY(qAbs(result.plots[2].points.constLast().x() - twoPi * twoPi) < 1e-12);
        QVERIFY(qAbs(result.plots[2].points.constLast().y() - twoPi) < 1e-12);

        ScriptResult invalid = engine.evaluate("para t, t, 2, 0");
        QCOMPARE(invalid.errorCount, 1);
        QVERIFY(eval.hasVariable("t"));
        QCOMPARE(eval.variables().value("t").value, 42.0);
        QCOMPARE(eval.variables().value("t").description, QString("Existing t"));
    }

    void testPlotPreservesExistingVariableAndRejectsInvalidSyntax() {
        Evaluator eval;
        eval.setVariable("x", 42.0, "Existing x");
        ScriptEngine engine(eval);

        ScriptResult result = engine.evaluate("plot x**2, x, -1, 1");
        QCOMPARE(result.plots.size(), 1);
        QCOMPARE(result.plots[0].points.constFirst().x(), -1.0);
        QVERIFY(eval.hasVariable("x"));
        QCOMPARE(eval.variables().value("x").value, 42.0);
        QCOMPARE(eval.variables().value("x").description, QString("Existing x"));

        ScriptResult invalid = engine.evaluate("plot(sin(x), x, 10, 0)");
        QCOMPARE(invalid.errorCount, 1);
        QVERIFY(invalid.lines[0].kind == ScriptLineKind::Error);

        ScriptResult missingArguments = engine.evaluate("plot sin(x), x, 0");
        QCOMPARE(missingArguments.errorCount, 1);
        QVERIFY(missingArguments.lines[0].kind == ScriptLineKind::Error);
    }

    void testPlotReportsUndefinedVariables() {
        Evaluator eval;
        ScriptEngine engine(eval);

        ScriptResult invalid = engine.evaluate(
            "plot sin(u)\n"
            "para sin(u), cos(u)\n"
            "para sin(t), cos(u)");
        QCOMPARE(invalid.errorCount, 3);
        QVERIFY(invalid.plots.isEmpty());
        QCOMPARE(invalid.lines.size(), 3);
        for (const ScriptLineResult &line : invalid.lines) {
            QCOMPARE(line.kind, ScriptLineKind::Error);
            QVERIFY(line.text.contains("Undefined variable or constant 'u'"));
        }
        QVERIFY(!eval.hasVariable("x"));
        QVERIFY(!eval.hasVariable("t"));
    }

    void testUnicodeIdentifiers() {
        Evaluator eval;

        // Greek letters
        EvalResult res1 = eval.evaluateLine("α := 10");
        QVERIFY(res1.success);
        QVERIFY(res1.isAssignment);
        QCOMPARE(res1.varName, "α");
        QCOMPARE(res1.value, 10.0);

        EvalResult res2 = eval.evaluateLine("α * 2");
        QVERIFY(res2.success);
        QCOMPARE(res2.value, 20.0);

        const EvalResult undefinedGreek = eval.evaluateLine("Δ");
        QVERIFY(!undefinedGreek.success);
        QCOMPARE(undefinedGreek.errorMessage,
                 QStringLiteral("Error: Undefined variable or constant 'Δ'"));

        // Cyrillic letters
        EvalResult res3 = eval.evaluateLine("переменная := 42");
        QVERIFY(res3.success);
        QCOMPARE(res3.value, 42.0);

        EvalResult res4 = eval.evaluateLine("переменная + 8");
        QVERIFY(res4.success);
        QCOMPARE(res4.value, 50.0);

        // Mixed / identifier with digits
        EvalResult res5 = eval.evaluateLine("β2 := 5");
        QVERIFY(res5.success);
        QCOMPARE(eval.evaluateLine("β2 ^ 2").value, 25.0);
    }
};

QTEST_MAIN(TestEvaluator)
#include "TestEvaluator.moc"
