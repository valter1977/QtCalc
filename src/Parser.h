#ifndef PARSER_H
#define PARSER_H

#include "Lexer.h"
#include "Evaluator.h"

#include <QString>
#include <vector>

class Parser {
public:
	Parser(const QString &input, Evaluator &evaluator, const QString &comment = QString());
	EvalResult parseStatement();

private:
	QString m_comment;
	QString m_input;
	Evaluator &m_evaluator;
	Lexer m_lexer;
	Token m_currentToken;

	void nextToken();
	double parseExpression();
	double parseTerm();
	double parseFactor();
	double parsePower();
	double parsePrimary();
	EvalResult parsePlotStatement(bool isParametric);
};

#endif
