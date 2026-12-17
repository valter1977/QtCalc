#ifndef PARSER_H
#define PARSER_H

#include "Lexer.h"
#include "Evaluator.h"
#include "Expression.h"

#include <QString>
#include <vector>

class Parser {
public:
	Parser(const QString &input, Evaluator &evaluator, const QString &comment = QString());
	EvalResult parseStatement();
	NumericValue evaluateExpressionOnly();

private:
	QString m_comment;
	QString m_input;
	Evaluator &m_evaluator;
	Lexer m_lexer;
	Token m_currentToken;

	void nextToken();
	ExpressionPtr parseExpression();
	ExpressionPtr parseTerm();
	ExpressionPtr parseFactor();
	ExpressionPtr parsePower();
	ExpressionPtr parsePrimary();
	EvalResult parsePlotStatement(bool isParametric);
	EvalResult parseClearStatement();
};

#endif
