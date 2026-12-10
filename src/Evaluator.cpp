#include "Evaluator.h"
#include "Parser.h"

#include <algorithm>
#include <exception>

Evaluator::Evaluator() = default;

const QMap<QString, VariableInfo> &Evaluator::variables() const { return m_store.variables(); }
const QMap<QString, VariableInfo> &Evaluator::constants() const { return m_store.constants(); }
void Evaluator::clearVariables() { m_store.clearVariables(); }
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
    if (trimmed.isEmpty()) {
        return {};
    }

    try {
        Parser parser(trimmed, *this, comment);
        return parser.parseStatement();
    } catch (const std::exception &error) {
        EvalResult result;
        result.success = false;
        result.errorMessage = QString("Error: %1").arg(error.what());
        return result;
    }
}
