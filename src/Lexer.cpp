#include "Lexer.h"

#include <cmath>

Lexer::Lexer(const QString &input) : m_input(input) {}

void Lexer::skipWhitespace() {
	while (m_position < m_input.size() && m_input[m_position].isSpace()) {
		++m_position;
	}
}

Token Lexer::nextToken() {
	skipWhitespace();

	if (m_position >= m_input.size()) {
		return {TokenType::Eof, "", 0.0, static_cast<std::size_t>(m_position)};
	}

	const std::size_t start = static_cast<std::size_t>(m_position);
	const QChar c = m_input[m_position];

	if (c == '*') {
		if (m_position + 1 < m_input.size() && m_input[m_position + 1] == '*') {
			m_position += 2;
			return {TokenType::Pow, "**", 0.0, start};
		}
		++m_position;
		return {TokenType::Star, "*", 0.0, start};
	}

	if (c == '^') {
		++m_position;
		return {TokenType::Pow, "^", 0.0, start};
	}

	if (c == '+') { ++m_position; return {TokenType::Plus, "+", 0.0, start}; }
	if (c == '-') { ++m_position; return {TokenType::Minus, "-", 0.0, start}; }
	if (c == '/') { ++m_position; return {TokenType::Slash, "/", 0.0, start}; }
	if (c == '%') { ++m_position; return {TokenType::Percent, "%", 0.0, start}; }
	if (c == ':' && m_position + 1 < m_input.size() && m_input[m_position + 1] == '=') {
		m_position += 2;
		return {TokenType::Assign, ":=", 0.0, start};
	}
	if (c == '(') { ++m_position; return {TokenType::LParen, "(", 0.0, start}; }
	if (c == ')') { ++m_position; return {TokenType::RParen, ")", 0.0, start}; }
	if (c == ',') { ++m_position; return {TokenType::Comma, ",", 0.0, start}; }

	if (c.isDigit() || c == '.') {
		std::size_t dotCount = 0;
		QString number;

		while (m_position < m_input.size()) {
			const QChar ch = m_input[m_position];
			if (ch == '.') {
				++dotCount;
				if (dotCount > 1) break;
				number += ch;
				++m_position;
			} else if (ch.isDigit()) {
				number += ch;
				++m_position;
			} else if ((ch == 'e' || ch == 'E') && !number.isEmpty() && number != ".") {
				QString exponent = ch;
				int peek = m_position + 1;
				if (peek < m_input.size() && (m_input[peek] == '+' || m_input[peek] == '-')) {
					exponent += m_input[peek];
					++peek;
				}
				if (peek < m_input.size() && m_input[peek].isDigit()) {
					m_position = peek;
					while (m_position < m_input.size() && m_input[m_position].isDigit()) {
						exponent += m_input[m_position];
						++m_position;
					}
					number += exponent;
				} else {
					break;
				}
			} else {
				break;
			}
		}

		if (number == ".") {
			return {TokenType::Invalid, ".", 0.0, start};
		}

		bool ok = false;
		const double value = number.toDouble(&ok);
		if (!ok || !std::isfinite(value)) {
			return {TokenType::Invalid, number.toStdString(), 0.0, start};
		}
		const bool imaginary = m_position < m_input.size() && m_input[m_position] == 'j';
		if (imaginary) ++m_position;
		return {TokenType::Number, number.toStdString(), value, start, imaginary};
	}

	if (c.isLetter() || c == '_') {
		QString identifier;
		while (m_position < m_input.size() &&
			   (m_input[m_position].isLetterOrNumber() || m_input[m_position] == '_')) {
			identifier += m_input[m_position];
			++m_position;
		}
		return {TokenType::Identifier, identifier.toStdString(), 0.0, start};
	}

	++m_position;
	return {TokenType::Invalid, QString(c).toUtf8().toStdString(), 0.0, start};
}
