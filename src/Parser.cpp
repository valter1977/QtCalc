#include "Parser.h"
#include "FunctionRegistry.h"
#include "EvalExceptions.h"
#include <QCoreApplication>
#include <QStringList>
#include <cmath>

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
				throw SyntaxException(QCoreApplication::translate(
					"Parser", "Unmatched ')' in plot statement").toStdString());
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
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "Unmatched '(' in plot statement").toStdString());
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
        throw ArithmeticException(QCoreApplication::translate(
            "Parser", "Arithmetic overflow or invalid numeric result").toStdString());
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

NumericValue Parser::evaluateExpressionOnly() {
	ExpressionPtr expression = parseExpression();
	if (m_currentToken.type != TokenType::Eof) {
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "Unexpected tokens after expression").toStdString(), m_currentToken.position);
	}
	return m_evaluator.evaluateExpression(*expression);
}

EvalResult Parser::parseStatement() {
	if (m_currentToken.type == TokenType::Identifier) {
		Lexer lookAhead = m_lexer;
		const Token lookAheadToken = lookAhead.nextToken();

		if (lookAheadToken.type == TokenType::Assign) {
			const std::string variableName = m_currentToken.text;
			if (m_evaluator.hasFunction(QString::fromStdString(variableName))) {
				throw SyntaxException(QCoreApplication::translate(
					"Parser", "Cannot assign to function '%1'").arg(QString::fromStdString(variableName)).toStdString(),
					m_currentToken.position);
			}
			// NOTE: Assigning to identifiers matching built-in constants is intentionally allowed.
			// The assigned variable takes precedence and hides the built-in constant during lookup
			// until all variables are cleared (see parsePrimary and clearVariables). Do not restrict this.

			nextToken();
			nextToken();

			ExpressionPtr expression = parseExpression();
			if (m_currentToken.type != TokenType::Eof) {
				throw SyntaxException(QCoreApplication::translate(
					"Parser", "Unexpected tokens after expression").toStdString(), m_currentToken.position);
			}
			const NumericValue value = m_evaluator.evaluateExpression(*expression);

			m_evaluator.setVariable(QString::fromStdString(variableName), value, m_comment);

			EvalResult result;
			result.success = true;
			result.kind = EvalKind::Assignment;
			result.numericValue = value;
			result.value = realPart(value);
			result.varName = QString::fromStdString(variableName);
			result.isAssignment = true;
			return result;
		}
	}

	if (m_currentToken.type == TokenType::Identifier && m_currentToken.text == "clear") {
		return parseClearStatement();
	}

	if (m_currentToken.type == TokenType::Identifier &&
		(m_currentToken.text == "plot" || m_currentToken.text == "para")) {
		Lexer lookAhead = m_lexer;
		const Token next = lookAhead.nextToken();
		if (next.type == TokenType::LParen || next.type == TokenType::Identifier ||
			next.type == TokenType::Number || next.type == TokenType::Minus ||
			next.type == TokenType::Plus) {
			return parsePlotStatement(m_currentToken.text == "para");
		}
	}

	ExpressionPtr expression = parseExpression();
	if (m_currentToken.type != TokenType::Eof) {
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "Unexpected tokens after expression").toStdString(), m_currentToken.position);
	}
	const NumericValue value = m_evaluator.evaluateExpression(*expression);

	EvalResult result;
	result.success = true;
	result.kind = EvalKind::Value;
	result.numericValue = value;
	result.value = realPart(value);
	return result;
}

EvalResult Parser::parseClearStatement() {
	const QString errorMessage = QCoreApplication::translate(
		"Parser", "clear expects '*' or a comma-separated list of identifiers");
	QStringList variableNames;

	nextToken();
	if (m_currentToken.type == TokenType::Star) {
		nextToken();
		if (m_currentToken.type != TokenType::Eof) {
			throw SyntaxException(errorMessage.toStdString(), m_currentToken.position);
		}
		m_evaluator.clearVariables();
	} else {
		while (true) {
			if (m_currentToken.type != TokenType::Identifier) {
				throw SyntaxException(errorMessage.toStdString(), m_currentToken.position);
			}
			variableNames.append(QString::fromStdString(m_currentToken.text));
			nextToken();
			if (m_currentToken.type == TokenType::Eof) {
				break;
			}
			if (m_currentToken.type != TokenType::Comma) {
				throw SyntaxException(errorMessage.toStdString(), m_currentToken.position);
			}
			nextToken();
		}

		for (const QString &variableName : variableNames) {
			m_evaluator.removeVariable(variableName);
		}
	}

	EvalResult result;
	result.kind = EvalKind::Clear;
	return result;
}

EvalResult Parser::parsePlotStatement(bool isParametric) {
	QString remainder = m_input.trimmed();
	Lexer plotLexer(remainder);
	const Token plotToken = plotLexer.nextToken();
	const QString statementName = isParametric ? QStringLiteral("para") : QStringLiteral("plot");
	if (plotToken.type != TokenType::Identifier || plotToken.text != statementName) {
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "Expected plot statement").toStdString(), plotToken.position);
	}

	remainder = remainder.mid(static_cast<int>(plotToken.position) + statementName.size()).trimmed();
	if (remainder.startsWith('(')) {
		if (!remainder.endsWith(')')) {
			throw SyntaxException(QCoreApplication::translate(
				"Parser", "Expected ')' after plot arguments").toStdString(), m_currentToken.position);
		}
		remainder = remainder.mid(1, remainder.size() - 2).trimmed();
	}

	const QStringList arguments = splitPlotArguments(remainder);
	const bool hasVariable = isParametric
		? (arguments.size() == 3 || arguments.size() == 5)
		: (arguments.size() == 2 || arguments.size() == 4);
	const bool hasExplicitRange = isParametric
		? (arguments.size() == 4 || arguments.size() == 5)
		: (arguments.size() == 3 || arguments.size() == 4);
	const QString expressionX = arguments.value(0).trimmed();
	const QString expressionY = isParametric ? arguments.value(1).trimmed() : QString();
	const QString variableName = hasVariable
		? arguments[isParametric ? 2 : 1].trimmed()
		: (isParametric ? QStringLiteral("t") : QStringLiteral("x"));
	const bool validArgumentCount = isParametric
		? (arguments.size() == 2 || arguments.size() == 3 || arguments.size() == 4 || arguments.size() == 5)
		: (arguments.size() == 1 || arguments.size() == 2 || arguments.size() == 3 || arguments.size() == 4);
	if (!validArgumentCount) {
		throw SyntaxException(isParametric
			? QCoreApplication::translate("Parser", "para expects 2, 3, 4, or 5 arguments: x-expression, y-expression[, variable][, minimum, maximum]").toStdString()
			: QCoreApplication::translate("Parser", "plot expects 1, 2, 3, or 4 arguments: expression[, variable][, minimum, maximum]").toStdString());
	}

	if (expressionX.isEmpty() || (isParametric && expressionY.isEmpty())) {
		throw SyntaxException(isParametric
			? QCoreApplication::translate("Parser", "para expressions cannot be empty").toStdString()
			: QCoreApplication::translate("Parser", "plot expression cannot be empty").toStdString());
	}
	if (!isIdentifierOnly(variableName)) {
		throw SyntaxException(isParametric
			? QCoreApplication::translate("Parser", "para variable must be an identifier").toStdString()
			: QCoreApplication::translate("Parser", "plot variable must be an identifier").toStdString());
	}
	if (expressionX.contains(":=") || (isParametric && expressionY.contains(":="))) {
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "plot expressions cannot contain assignments").toStdString(), m_currentToken.position);
	}

	double minimum = isParametric ? 0.0 : -10.0;
	double maximum = isParametric ? 2.0 * std::acos(-1.0) : 10.0;
	if (hasExplicitRange) {
		const int minimumIndex = (isParametric ? 2 : 1) + (hasVariable ? 1 : 0);
		try {
			const NumericValue minimumValue = m_evaluator.evaluateExpressionText(arguments[minimumIndex]);
			const NumericValue maximumValue = m_evaluator.evaluateExpressionText(arguments[minimumIndex + 1]);
			if (!isReal(minimumValue) || !isReal(maximumValue)) {
				throw SyntaxException(QCoreApplication::translate(
					"Parser", "plot range endpoints must be real expressions").toStdString());
			}
			minimum = std::get<double>(minimumValue);
			maximum = std::get<double>(maximumValue);
		} catch (const EvalException &) {
			throw SyntaxException(QCoreApplication::translate(
				"Parser", "plot range endpoints must be numeric expressions").toStdString());
		}
		if (!std::isfinite(minimum) || !std::isfinite(maximum)) {
			throw ArithmeticException(QCoreApplication::translate(
				"Parser", "plot range endpoints must be finite").toStdString());
		}
		if (!(maximum >= minimum)) {
			throw SyntaxException(QCoreApplication::translate(
				"Parser", "plot maximum must be greater than or equal to minimum").toStdString());
		}
		if (!std::isfinite(maximum - minimum)) {
			throw ArithmeticException(QCoreApplication::translate(
				"Parser", "plot range is too large").toStdString());
		}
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

ExpressionPtr Parser::parseExpression() {
	ExpressionPtr left = parseTerm();
	while (m_currentToken.type == TokenType::Plus || m_currentToken.type == TokenType::Minus) {
		const BinaryOperator op = m_currentToken.type == TokenType::Plus
			? BinaryOperator::Add : BinaryOperator::Subtract;
		nextToken();
		left = std::make_unique<BinaryExpression>(op, std::move(left), parseTerm());
	}
	return left;
}

ExpressionPtr Parser::parseTerm() {
	ExpressionPtr left = parseFactor();
	while (m_currentToken.type == TokenType::Star ||
		   m_currentToken.type == TokenType::Slash ||
		   m_currentToken.type == TokenType::Percent) {
		BinaryOperator op = BinaryOperator::Multiply;
		if (m_currentToken.type == TokenType::Slash) op = BinaryOperator::Divide;
		if (m_currentToken.type == TokenType::Percent) op = BinaryOperator::Modulo;
		nextToken();
		left = std::make_unique<BinaryExpression>(op, std::move(left), parseFactor());
	}
	return left;
}

ExpressionPtr Parser::parseFactor() {
	if (m_currentToken.type == TokenType::Plus) {
		nextToken();
		return std::make_unique<UnaryExpression>(UnaryOperator::Plus, parseFactor());
	}
	if (m_currentToken.type == TokenType::Minus) {
		nextToken();
		return std::make_unique<UnaryExpression>(UnaryOperator::Minus, parseFactor());
	}
	return parsePower();
}

ExpressionPtr Parser::parsePower() {
	ExpressionPtr left = parsePrimary();
	if (m_currentToken.type == TokenType::Pow) {
		nextToken();
		left = std::make_unique<BinaryExpression>(
			BinaryOperator::Power, std::move(left), parseFactor());
	}
	return left;
}

ExpressionPtr Parser::parsePrimary() {
	if (m_currentToken.type == TokenType::Number) {
		const double value = m_currentToken.numberValue;
		const bool imaginary = m_currentToken.imaginary;
		nextToken();
		return std::make_unique<NumberExpression>(imaginary
			? NumericValue(std::complex<double>(0.0, value)) : NumericValue(value));
	}

	if (m_currentToken.type == TokenType::LParen) {
		const std::size_t position = m_currentToken.position;
		nextToken();
		ExpressionPtr value = parseExpression();
		if (m_currentToken.type != TokenType::RParen) {
			throw SyntaxException(QCoreApplication::translate("Parser", "Expected ')'" ).toStdString(), position);
		}
		nextToken();
		return value;
	}

	if (m_currentToken.type == TokenType::Identifier) {
		const std::string identifier = m_currentToken.text;
		const std::size_t position = m_currentToken.position;
		nextToken();

		if (m_currentToken.type == TokenType::LParen) {
			nextToken();
			std::vector<ExpressionPtr> arguments;
			if (m_currentToken.type != TokenType::RParen) {
				arguments.push_back(parseExpression());
				while (m_currentToken.type == TokenType::Comma) {
					nextToken();
					arguments.push_back(parseExpression());
				}
			}
			if (m_currentToken.type != TokenType::RParen) {
				throw SyntaxException(QCoreApplication::translate(
					"Parser", "Expected ')' after function arguments").toStdString(), position);
			}
			nextToken();
			return std::make_unique<FunctionExpression>(identifier, std::move(arguments));
		}

		return std::make_unique<VariableExpression>(identifier);
	}

	if (m_currentToken.type == TokenType::Invalid) {
		throw SyntaxException(QCoreApplication::translate(
			"Parser", "Invalid character or symbol '%1'").arg(QString::fromStdString(m_currentToken.text)).toStdString(),
			m_currentToken.position);
	}

	throw SyntaxException(QCoreApplication::translate(
		"Parser", "Syntax error near '%1'").arg(QString::fromStdString(m_currentToken.text)).toStdString(),
		m_currentToken.position);
}
