#include "Parser.h"
#include "FunctionRegistry.h"
#include <cmath>
#include <stdexcept>

namespace {
double validateFinite(double value) {
    if (!std::isfinite(value)) {
        throw std::runtime_error("Arithmetic overflow or invalid numeric result");
    }
    return value;
}
}

Parser::Parser(const QString &input, Evaluator &evaluator, const QString &comment)
	: m_comment(comment), m_evaluator(evaluator), m_lexer(input) {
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
