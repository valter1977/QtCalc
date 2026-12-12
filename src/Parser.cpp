#include "Parser.h"
#include "FunctionRegistry.h"
#include <cmath>
#include <stdexcept>

namespace {

QStringList splitPlotArguments(const QString &arguments) {
	QStringList parts;
	QString current;
	int depth = 0;

	for (const QChar c : arguments) {
		if (c == '(') {
			++depth;
		} else if (c == ')') {
			--depth;
			if (depth < 0) {
				throw std::runtime_error("Unmatched ')' in plot statement");
			}
		}

		if (c == ',' && depth == 0) {
			parts.append(current.trimmed());
			current.clear();
		} else {
			current += c;
		}
	}

	if (depth != 0) {
		throw std::runtime_error("Unmatched '(' in plot statement");
	}
	parts.append(current.trimmed());
	return parts;
}

bool isIdentifierOnly(const QString &text) {
	Lexer lexer(text.trimmed());
	const Token identifier = lexer.nextToken();
	if (identifier.type != TokenType::Identifier) {
		return false;
	}
	return lexer.nextToken().type == TokenType::Eof;
}

double validateFinite(double value) {
    if (!std::isfinite(value)) {
        throw std::runtime_error("Arithmetic overflow or invalid numeric result");
    }
    return value;
}
}

Parser::Parser(const QString &input, Evaluator &evaluator, const QString &comment)
	: m_comment(comment), m_input(input), m_evaluator(evaluator), m_lexer(input) {
	nextToken();
}

void Parser::nextToken() {
	m_currentToken = m_lexer.nextToken();
}

EvalResult Parser::parseStatement() {
	if (m_currentToken.type == TokenType::Identifier) {
		Lexer lookAhead = m_lexer;
		const Token lookAheadToken = lookAhead.nextToken();

		if (lookAheadToken.type == TokenType::Assign) {
			const std::string variableName = m_currentToken.text;
			if (FunctionRegistry::isBuiltIn(variableName)) {
				throw std::runtime_error("Cannot assign to built-in function '" + variableName + "'");
			}
			// NOTE: Assigning to identifiers matching built-in constants is intentionally allowed.
			// The assigned variable takes precedence and hides the built-in constant during lookup
			// until all variables are cleared (see parsePrimary and clearVariables). Do not restrict this.

			nextToken();
			nextToken();

			const double value = parseExpression();
			if (m_currentToken.type != TokenType::Eof) {
				throw std::runtime_error("Unexpected tokens after expression");
			}

			m_evaluator.setVariable(QString::fromStdString(variableName), value, m_comment);

			EvalResult result;
			result.success = true;
			result.kind = EvalKind::Assignment;
			result.value = value;
			result.varName = QString::fromStdString(variableName);
			result.isAssignment = true;
			return result;
		}
	}

	if (m_currentToken.type == TokenType::Identifier &&
		(m_currentToken.text == "plot" || m_currentToken.text == "para")) {
		return parsePlotStatement(m_currentToken.text == "para");
	}

	const double value = parseExpression();
	if (m_currentToken.type != TokenType::Eof) {
		throw std::runtime_error("Unexpected tokens after expression");
	}

	EvalResult result;
	result.success = true;
	result.kind = EvalKind::Value;
	result.value = value;
	return result;
}

EvalResult Parser::parsePlotStatement(bool isParametric) {
	QString remainder = m_input.trimmed();
	Lexer plotLexer(remainder);
	const Token plotToken = plotLexer.nextToken();
	const QString statementName = isParametric ? QStringLiteral("para") : QStringLiteral("plot");
	if (plotToken.type != TokenType::Identifier || plotToken.text != statementName) {
		throw std::runtime_error("Expected plot statement");
	}

	remainder = remainder.mid(static_cast<int>(plotToken.position) + statementName.size()).trimmed();
	if (remainder.startsWith('(')) {
		if (!remainder.endsWith(')')) {
			throw std::runtime_error("Expected ')' after plot arguments");
		}
		remainder = remainder.mid(1, remainder.size() - 2).trimmed();
	}

	const QStringList arguments = splitPlotArguments(remainder);
	const bool hasExplicitRange = isParametric ? arguments.size() == 5 : arguments.size() == 4;
	const bool hasVariable = isParametric ? arguments.size() >= 3 : arguments.size() >= 2;
	const QString expressionX = arguments.value(0).trimmed();
	const QString expressionY = isParametric ? arguments.value(1).trimmed() : QString();
	const QString variableName = hasVariable
		? arguments[isParametric ? 2 : 1].trimmed()
		: (isParametric ? QStringLiteral("t") : QStringLiteral("x"));
	const bool validArgumentCount = isParametric
		? (arguments.size() == 2 || arguments.size() == 3 || arguments.size() == 5)
		: (arguments.size() == 1 || arguments.size() == 2 || arguments.size() == 4);
	if (!validArgumentCount) {
		throw std::runtime_error(isParametric
			? "para expects 2, 3, or 5 arguments: x-expression, y-expression[, variable[, minimum, maximum]]"
			: "plot expects 1, 2, or 4 arguments: expression[, variable[, minimum, maximum]]");
	}

	if (expressionX.isEmpty() || (isParametric && expressionY.isEmpty())) {
		throw std::runtime_error(isParametric
			? "para expressions cannot be empty"
			: "plot expression cannot be empty");
	}
	if (!isIdentifierOnly(variableName)) {
		throw std::runtime_error(isParametric
			? "para variable must be an identifier"
			: "plot variable must be an identifier");
	}
	if (expressionX.contains(":=") || (isParametric && expressionY.contains(":="))) {
		throw std::runtime_error("plot expressions cannot contain assignments");
	}

	double minimum = isParametric ? 0.0 : -10.0;
	double maximum = isParametric ? 2.0 * std::acos(-1.0) : 10.0;
	if (hasExplicitRange) {
		const int minimumIndex = isParametric ? 3 : 2;
		const EvalResult minimumResult = m_evaluator.evaluateLine(arguments[minimumIndex]);
		if (!minimumResult.success || minimumResult.kind != EvalKind::Value) {
			throw std::runtime_error("plot minimum must be a numeric expression");
		}
		const EvalResult maximumResult = m_evaluator.evaluateLine(arguments[minimumIndex + 1]);
		if (!maximumResult.success || maximumResult.kind != EvalKind::Value) {
			throw std::runtime_error("plot maximum must be a numeric expression");
		}
		if (!(maximumResult.value >= minimumResult.value)) {
			throw std::runtime_error("plot maximum must be greater than or equal to minimum");
		}
		minimum = minimumResult.value;
		maximum = maximumResult.value;
	}

	EvalResult result;
	result.success = true;
	result.kind = EvalKind::Plot;
	result.expressionText = expressionX;
	result.secondExpressionText = expressionY;
	result.variableName = variableName;
	result.plotMinimum = minimum;
	result.plotMaximum = maximum;
	result.isParametricPlot = isParametric;
	return result;
}

double Parser::parseExpression() {
	double left = parseTerm();

	while (m_currentToken.type == TokenType::Plus || m_currentToken.type == TokenType::Minus) {
		const TokenType op = m_currentToken.type;
		nextToken();
		const double right = parseTerm();
		left = validateFinite(op == TokenType::Plus ? left + right : left - right);
	}

	return left;
}

double Parser::parseTerm() {
	double left = parseFactor();

	while (m_currentToken.type == TokenType::Star ||
		   m_currentToken.type == TokenType::Slash ||
		   m_currentToken.type == TokenType::Percent) {
		const TokenType op = m_currentToken.type;
		nextToken();
		const double right = parseFactor();

		if (op == TokenType::Star) {
			left = validateFinite(left * right);
		} else if (op == TokenType::Slash) {
			if (std::abs(right) < 1e-15) throw std::runtime_error("Division by zero");
			left = validateFinite(left / right);
		} else {
			if (std::abs(right) < 1e-15) throw std::runtime_error("Modulo by zero");
			left = validateFinite(std::fmod(left, right));
		}
	}

	return left;
}

double Parser::parseFactor() {
	if (m_currentToken.type == TokenType::Plus) {
		nextToken();
		return parseFactor();
	}
	if (m_currentToken.type == TokenType::Minus) {
		nextToken();
		return -parseFactor();
	}
	return parsePower();
}

double Parser::parsePower() {
	double left = parsePrimary();

	if (m_currentToken.type == TokenType::Pow) {
		nextToken();
		const double right = parsePower();
		left = validateFinite(std::pow(left, right));
	}

	return left;
}

double Parser::parsePrimary() {
	if (m_currentToken.type == TokenType::Number) {
		const double value = m_currentToken.numberValue;
		nextToken();
		return value;
	}

	if (m_currentToken.type == TokenType::LParen) {
		nextToken();
		const double value = parseExpression();
		if (m_currentToken.type != TokenType::RParen) throw std::runtime_error("Expected ')'");
		nextToken();
		return value;
	}

	if (m_currentToken.type == TokenType::Identifier) {
		const std::string identifier = m_currentToken.text;
		nextToken();

		if (m_currentToken.type == TokenType::LParen) {
			nextToken();
			std::vector<double> arguments;
			if (m_currentToken.type != TokenType::RParen) {
				arguments.push_back(parseExpression());
				while (m_currentToken.type == TokenType::Comma) {
					nextToken();
					arguments.push_back(parseExpression());
				}
			}
			if (m_currentToken.type != TokenType::RParen) {
				throw std::runtime_error("Expected ')' after function arguments");
			}
			nextToken();
			return FunctionRegistry::call(identifier, arguments);
		}

		const QString name = QString::fromStdString(identifier);
		// NOTE: Variable lookup takes precedence over constants, ensuring that user variables
		// successfully hide built-in constants with the same name until variables are cleared.
		if (m_evaluator.hasVariable(name)) return m_evaluator.variables().value(name).value;
		if (m_evaluator.hasConstant(name)) return m_evaluator.constants().value(name).value;

		throw std::runtime_error("Undefined variable or constant '" + identifier + "'");
	}

	if (m_currentToken.type == TokenType::Invalid) {
		throw std::runtime_error("Invalid character or symbol '" + m_currentToken.text + "'");
	}

	throw std::runtime_error("Syntax error near '" + m_currentToken.text + "'");
}
