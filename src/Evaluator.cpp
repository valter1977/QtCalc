#include "Evaluator.h"
#include "Parser.h"

#include <algorithm>
#include <exception>

Evaluator::Evaluator() = default;

const QMap<QString, VariableInfo> &Evaluator::variables() const { return m_store.variables(); }
const QMap<QString, VariableInfo> &Evaluator::constants() const { return m_store.constants(); }
void Evaluator::clearVariables() { m_store.clearVariables(); }
void Evaluator::removeVariable(const QString &name) { m_store.removeVariable(name); }
void Evaluator::setVariable(const QString &name, double value, const QString &description) { m_store.setVariable(name, value, description); }
bool Evaluator::hasVariable(const QString &name) const { return m_store.hasVariable(name); }
bool Evaluator::hasConstant(const QString &name) const { return m_store.hasConstant(name); }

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
    } catch (const std::exception &error) {
        const QString message = QString::fromLocal8Bit(error.what());
        EvalResult result;
        result.success = false;
        result.kind = EvalKind::Error;
        result.errorMessage = QString("Error: %1").arg(message);

        if (message.contains("Domain error", Qt::CaseSensitive)) {
            result.errorCategory = EvalErrorCategory::Domain;
        } else if (message.contains("Division by zero", Qt::CaseSensitive) ||
                   message.contains("Modulo by zero", Qt::CaseSensitive) ||
                   message.contains("overflow", Qt::CaseSensitive)) {
            result.errorCategory = EvalErrorCategory::Arithmetic;
        } else if (message.contains("Undefined variable", Qt::CaseSensitive)) {
            result.errorCategory = EvalErrorCategory::UndefinedName;
        } else if (message.contains("Unknown function", Qt::CaseSensitive)) {
            result.errorCategory = EvalErrorCategory::UndefinedName;
        } else {
            result.errorCategory = EvalErrorCategory::Syntax;
        }
        return result;
    }
}
