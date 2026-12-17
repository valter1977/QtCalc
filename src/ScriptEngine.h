#ifndef SCRIPT_ENGINE_H
#define SCRIPT_ENGINE_H

#include "Evaluator.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QPointF>

enum class ScriptLineKind {
	Comment,
	Expression,
	Assignment,
	Plot,
	Clear,
	Error
};

struct PlotLine {
	QString expression;
	QString secondExpression;
	QString variableName;
	double minimum = 0.0;
	double maximum = 0.0;
	bool isParametric = false;
	QList<QPointF> points;
};

struct ScriptLineResult {
	QString source;
	QString text;
	ScriptLineKind kind = ScriptLineKind::Comment;
	double value = 0.0;
	NumericValue numericValue = 0.0;
};

struct ScriptResult {
	QList<ScriptLineResult> lines;
	QList<PlotLine> plots;
	int evaluatedLineCount = 0;
	int errorCount = 0;
};

class ScriptEngine {
public:
	explicit ScriptEngine(Evaluator &evaluator);

	ScriptResult evaluate(const QString &script);

private:
	Evaluator &m_evaluator;
};

#endif
