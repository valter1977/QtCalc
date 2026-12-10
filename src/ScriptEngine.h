#ifndef SCRIPT_ENGINE_H
#define SCRIPT_ENGINE_H

#include "Evaluator.h"

#include <QList>
#include <QString>
#include <QStringList>

enum class ScriptLineKind {
	Comment,
	Expression,
	Assignment,
	Error
};

struct ScriptLineResult {
	QString source;
	QString text;
	ScriptLineKind kind = ScriptLineKind::Comment;
	double value = 0.0;
};

struct ScriptResult {
	QList<ScriptLineResult> lines;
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
