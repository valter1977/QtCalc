#include "ScriptEngine.h"

#include <cmath>
#include <limits>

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

		if (evaluated.kind == EvalKind::Clear) {
			lineResult.kind = ScriptLineKind::Clear;
			result.lines.append(lineResult);
			continue;
		}

		if (evaluated.kind == EvalKind::Plot) {
			lineResult.kind = ScriptLineKind::Plot;
			lineResult.text = evaluated.expressionText;

			PlotLine plot;
			plot.expression = evaluated.expressionText;
			plot.secondExpression = evaluated.secondExpressionText;
			plot.variableName = evaluated.variableName;
			plot.minimum = evaluated.plotMinimum;
			plot.maximum = evaluated.plotMaximum;
			plot.isParametric = evaluated.isParametricPlot;

			const bool hadVariable = m_evaluator.hasVariable(evaluated.variableName);
			VariableInfo previous;
			if (hadVariable) {
				previous = m_evaluator.variables().value(evaluated.variableName);
			}

			QString plotError;
			for (int index = 0; index < kPlotSamples; ++index) {
				const double fraction = static_cast<double>(index) / (kPlotSamples - 1);
				const double x = index == 0
					? evaluated.plotMinimum
					: (index == kPlotSamples - 1
						? evaluated.plotMaximum
						: (1.0 - fraction) * evaluated.plotMinimum + fraction * evaluated.plotMaximum);
				m_evaluator.setVariable(evaluated.variableName, x);
				const EvalResult pointX = m_evaluator.evaluateLine(evaluated.expressionText);
				if (!pointX.success || pointX.kind != EvalKind::Value || !isReal(pointX.numericValue) || !std::isfinite(pointX.value)) {
					if (pointX.errorCategory == EvalErrorCategory::UndefinedName) {
						plotError = pointX.errorMessage;
						break;
					}
					const double nan = std::numeric_limits<double>::quiet_NaN();
					if (evaluated.isParametricPlot) {
						plot.points.append(QPointF(nan, nan));
					} else {
						plot.points.append(QPointF(x, nan));
					}
					continue;
				}
				if (evaluated.isParametricPlot) {
					const EvalResult pointY = m_evaluator.evaluateLine(evaluated.secondExpressionText);
					if (pointY.success && pointY.kind == EvalKind::Value && isReal(pointY.numericValue) && std::isfinite(pointY.value)) {
						plot.points.append(QPointF(pointX.value, pointY.value));
					} else {
						if (pointY.errorCategory == EvalErrorCategory::UndefinedName) {
							plotError = pointY.errorMessage;
							break;
						}
						plot.points.append(QPointF(pointX.value, std::numeric_limits<double>::quiet_NaN()));
					}
				} else {
					plot.points.append(QPointF(x, pointX.value));
				}
			}

			if (hadVariable) {
				m_evaluator.setVariable(evaluated.variableName, previous.numericValue, previous.description);
			} else {
				m_evaluator.removeVariable(evaluated.variableName);
			}

			if (!plotError.isEmpty()) {
				++result.errorCount;
				lineResult.kind = ScriptLineKind::Error;
				lineResult.text = plotError;
				result.lines.append(lineResult);
				continue;
			}

			result.plots.append(plot);
			lineResult.source = line;
			result.lines.append(lineResult);
			continue;
		}

		lineResult.value = evaluated.value;
		lineResult.numericValue = evaluated.numericValue;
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
