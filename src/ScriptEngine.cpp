#include "ScriptEngine.h"

#include <cmath>

namespace {
constexpr int kPlotSamples = 501;
}

ScriptEngine::ScriptEngine(Evaluator &evaluator) : m_evaluator(evaluator) {}

ScriptResult ScriptEngine::evaluate(const QString &script) {
	ScriptResult result;
	const QStringList lines = script.split('\n');

	for (const QString &line : lines) {
		ScriptLineResult lineResult;
		lineResult.source = line;

		const QString trimmed = line.trimmed();
		if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith("//")) {
			lineResult.kind = ScriptLineKind::Comment;
			lineResult.text = line;
			result.lines.append(lineResult);
			continue;
		}

		++result.evaluatedLineCount;
		const EvalResult evaluated = m_evaluator.evaluateLine(line);

		if (!evaluated.success || evaluated.kind == EvalKind::Error) {
			++result.errorCount;
			lineResult.kind = ScriptLineKind::Error;
			lineResult.text = evaluated.errorMessage;
			result.lines.append(lineResult);
			continue;
		}

		if (evaluated.kind == EvalKind::Plot) {
			lineResult.kind = ScriptLineKind::Plot;
			lineResult.text = evaluated.expressionText;

			PlotLine plot;
			plot.expression = evaluated.expressionText;
			plot.variableName = evaluated.variableName;
			plot.minimum = evaluated.plotMinimum;
			plot.maximum = evaluated.plotMaximum;

			const bool hadVariable = m_evaluator.hasVariable(evaluated.variableName);
			VariableInfo previous;
			if (hadVariable) {
				previous = m_evaluator.variables().value(evaluated.variableName);
			}

			for (int index = 0; index < kPlotSamples; ++index) {
				const double fraction = static_cast<double>(index) / (kPlotSamples - 1);
				const double x = evaluated.plotMinimum +
							 fraction * (evaluated.plotMaximum - evaluated.plotMinimum);
				m_evaluator.setVariable(evaluated.variableName, x);
				const EvalResult point = m_evaluator.evaluateLine(evaluated.expressionText);
				if (point.success && point.kind == EvalKind::Value && std::isfinite(point.value)) {
					plot.points.append(QPointF(x, point.value));
				}
			}

			if (hadVariable) {
				m_evaluator.setVariable(evaluated.variableName, previous.value, previous.description);
			} else {
				m_evaluator.removeVariable(evaluated.variableName);
			}

			result.plots.append(plot);
			lineResult.source = line;
			result.lines.append(lineResult);
			continue;
		}

		lineResult.value = evaluated.value;
		if (evaluated.isAssignment) {
			lineResult.kind = ScriptLineKind::Assignment;
			lineResult.text = evaluated.varName;
		} else {
			lineResult.kind = ScriptLineKind::Expression;
		}
		result.lines.append(lineResult);
	}

	return result;
}
