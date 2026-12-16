#ifndef LEXER_H
#define LEXER_H

#include <QString>
#include <cstddef>
#include <string>

enum class TokenType {
	Number,
	Identifier,
	Plus,
	Minus,
	Star,
	Slash,
	Percent,
	Pow,
	Assign,
	LParen,
	RParen,
	Comma,
	Eof,
	Invalid
};

struct Token {
	TokenType type = TokenType::Eof;
	std::string text;
	double numberValue = 0.0;
	std::size_t position = 0;
	bool imaginary = false;
};

class Lexer {
public:
	explicit Lexer(const QString &input);

	Token nextToken();

private:
	QString m_input;
	int m_position = 0;

	void skipWhitespace();
};

#endif
