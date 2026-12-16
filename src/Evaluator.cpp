#include "Evaluator.h"
#include "Parser.h"
#include "Expression.h"
#include "EvalExceptions.h"

#include <QCoreApplication>
#include <algorithm>
#include <exception>
#include <utility>

Evaluator::Evaluator() = default;

const QMap<QString, VariableInfo> &Evaluator::variables() const { return m_store.variables(); }
const QMap<QString, VariableInfo> &Evaluator::constants() const { return m_store.constants(); }
const QMap<QString, FunctionDefinition> &Evaluator::functions() const { return m_functionRegistry.functions(); }
void Evaluator::clearVariables() { m_store.clearVariables(); }
void Evaluator::removeVariable(const QString &name) { m_store.removeVariable(name); }
void Evaluator::setVariable(const QString &name, double value, const QString &description) { m_store.setVariable(name, value, description); }
void Evaluator::setVariable(const QString &name, NumericValue value, const QString &description) { m_store.setVariable(name, std::move(value), description); }
void Evaluator::registerFunction(const QString &name, FunctionDefinition definition) { m_functionRegistry.registerFunction(name, std::move(definition)); }
bool Evaluator::hasVariable(const QString &name) const { return m_store.hasVariable(name); }
bool Evaluator::hasConstant(const QString &name) const { return m_store.hasConstant(name); }
bool Evaluator::hasFunction(const QString &name) const { return m_functionRegistry.hasFunction(name); }
NumericValue Evaluator::callFunction(const QString &name, const std::vector<NumericValue> &arguments) const { return m_functionRegistry.call(name, arguments); }
double Evaluator::callFunction(const QString &name, const std::vector<double> &arguments) const { return m_functionRegistry.call(name, arguments); }
NumericValue Evaluator::evaluateExpression(const Expression &expression) const { return expression.evaluate(*this); }
NumericValue Evaluator::evaluateExpressionText(const QString &text) {
    Parser parser(text.trimmed(), *this);
    return parser.evaluateExpressionOnly();
}

EvalResult Evaluator::evaluateLine(const QString &line) {
    const int hashIndex = line.indexOf('#');
    const int slashIndex = line.indexOf("//");

    int commentIndex = -1;
    if (hashIndex != -1 && slashIndex != -1) {
        commentIndex = std::min(hashIndex, slashIndex);
    } else if (hashIndex != -1) {
        commentIndex = hashIndex;
    } else if (slashIndex != -1) {
        commentIndex = slashIndex;
    }

    QString code = line;
    QString comment;
    if (commentIndex != -1) {
        code = line.left(commentIndex);
        const QString rawComment = line.mid(commentIndex);
        if (rawComment.startsWith("//")) {
            comment = rawComment.mid(2).trimmed();
        } else if (rawComment.startsWith('#')) {
            comment = rawComment.mid(1).trimmed();
        }
    }

    const QString trimmed = code.trimmed();
    if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith("//")) {
        EvalResult result;
        result.success = true;
        result.kind = EvalKind::Comment;
        return result;
    }

    try {
        Parser parser(trimmed, *this, comment);
        return parser.parseStatement();
    } catch (const EvalException &error) {
        const QString message = QString::fromUtf8(error.what());
        EvalResult result;
        result.success = false;
        result.kind = EvalKind::Error;
        result.errorMessage = QCoreApplication::translate("Evaluator", "Error: %1").arg(message);
        result.errorCategory = error.category();
        result.sourcePosition = error.position();
        return result;
    } catch (const std::exception &error) {
        const QString message = QString::fromUtf8(error.what());
        EvalResult result;
        result.success = false;
        result.kind = EvalKind::Error;
        result.errorMessage = QCoreApplication::translate("Evaluator", "Error: %1").arg(message);
        result.errorCategory = EvalErrorCategory::Unknown;
        return result;
    }
}
