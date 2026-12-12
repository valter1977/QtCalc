#include "PlotDialog.h"

#include "qcustomplot.h"

#include <QColor>
#include <QPen>
#include <QVBoxLayout>
#include <QtMath>

#include <cmath>

PlotDialog::PlotDialog(QWidget *parent)
	: QDialog(parent) {
	setWindowTitle("Plot");
	resize(800, 520);

	m_plot = new QCustomPlot(this);
	m_plot->legend->setVisible(true);
	m_plot->xAxis->setLabel("x");
	m_plot->yAxis->setLabel("y");
	m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom | QCP::iSelectPlottables);

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->addWidget(m_plot);
}

void PlotDialog::clearPlots() {
	if (m_plot->plottableCount() == 0) {
		return;
	}

	m_plot->clearPlottables();
	m_plot->xAxis->setLabel("x");
	m_plot->yAxis->setLabel("y");
	m_plot->xAxis->setRange(-1.0, 1.0);
	m_plot->yAxis->setRange(-1.0, 1.0);
	if (isVisible()) {
		m_plot->replot();
	}
}

void PlotDialog::setPlotFont(const QFont &font) {
	setFont(font);
	m_plot->setFont(font);
	m_plot->xAxis->setTickLabelFont(font);
	m_plot->xAxis->setLabelFont(font);
	m_plot->yAxis->setTickLabelFont(font);
	m_plot->yAxis->setLabelFont(font);
	m_plot->legend->setFont(font);
	m_plot->replot();
}

void PlotDialog::addPlot(const QString &expression,
						 const QString &variableName,
						 double minimum,
						 double maximum,
						 const QList<QPointF> &points) {
	QCPGraph *graph = m_plot->addGraph();
	const int curveIndex = m_plot->plottableCount() - 1;
	const qreal hue = std::fmod(curveIndex * 137.50776405003785, 360.0) / 360.0;
	graph->setPen(QPen(QColor::fromHsvF(hue, 0.78, 0.88), 2.0));
	graph->setName(expression);
	graph->setLineStyle(QCPGraph::lsLine);
	graph->setScatterStyle(QCPScatterStyle::ssNone);

	QVector<double> xValues;
	QVector<double> yValues;
	xValues.reserve(points.size());
	yValues.reserve(points.size());
	for (const QPointF &point : points) {
		xValues.append(point.x());
		yValues.append(point.y());
	}
	graph->setData(xValues, yValues);

	m_plot->xAxis->setLabel(variableName);
	double xMinimum = minimum;
	double xMaximum = maximum;
	if (xMinimum == xMaximum) {
		xMinimum -= 1.0;
		xMaximum += 1.0;
	}
	if (m_plot->plottableCount() == 1) {
		m_plot->xAxis->setRange(xMinimum, xMaximum);
	} else {
		m_plot->xAxis->setRange(qMin(m_plot->xAxis->range().lower, xMinimum),
								qMax(m_plot->xAxis->range().upper, xMaximum));
	}

	bool foundFiniteY = false;
	double yMinimum = 0.0;
	double yMaximum = 0.0;
	for (const QPointF &point : points) {
		if (!std::isfinite(point.y())) continue;
		if (!foundFiniteY) {
			yMinimum = yMaximum = point.y();
			foundFiniteY = true;
		} else {
			yMinimum = qMin(yMinimum, point.y());
			yMaximum = qMax(yMaximum, point.y());
		}
	}
	if (foundFiniteY) {
		if (yMinimum == yMaximum) {
			yMinimum -= 1.0;
			yMaximum += 1.0;
		}
		const double margin = (yMaximum - yMinimum) * 0.05;
		if (m_plot->plottableCount() == 1) {
			m_plot->yAxis->setRange(yMinimum - margin, yMaximum + margin);
		} else {
		m_plot->yAxis->setRange(qMin(m_plot->yAxis->range().lower, yMinimum - margin),
								qMax(m_plot->yAxis->range().upper, yMaximum + margin));
		}
	}

	m_plot->replot();
}

void PlotDialog::addParametricPlot(const QString &xExpression,
							   const QString &yExpression,
							   const QList<QPointF> &points) {
	auto *curve = new QCPCurve(m_plot->xAxis, m_plot->yAxis);
	const int curveIndex = m_plot->plottableCount() - 1;
	const qreal hue = std::fmod(curveIndex * 137.50776405003785, 360.0) / 360.0;
	curve->setPen(QPen(QColor::fromHsvF(hue, 0.78, 0.88), 2.0));
	curve->setName(QStringLiteral("(%1, %2)").arg(xExpression, yExpression));
	curve->setLineStyle(QCPCurve::lsLine);
	curve->setScatterStyle(QCPScatterStyle::ssNone);

	QVector<double> tValues;
	QVector<double> xValues;
	QVector<double> yValues;
	tValues.reserve(points.size());
	xValues.reserve(points.size());
	yValues.reserve(points.size());
	for (int index = 0; index < points.size(); ++index) {
		const QPointF &point = points[index];
		tValues.append(index);
		xValues.append(point.x());
		yValues.append(point.y());
	}
	curve->setData(tValues, xValues, yValues, true);

	auto coordinateRange = [&points](bool useX) {
		bool found = false;
		double minimum = 0.0;
		double maximum = 0.0;
		for (const QPointF &point : points) {
			const double value = useX ? point.x() : point.y();
			if (!std::isfinite(value)) continue;
			if (!found) {
				minimum = maximum = value;
				found = true;
			} else {
				minimum = qMin(minimum, value);
				maximum = qMax(maximum, value);
			}
		}
		if (!found) return QCPRange(-1.0, 1.0);
		if (minimum == maximum) {
			minimum -= 1.0;
			maximum += 1.0;
		} else {
			const double margin = (maximum - minimum) * 0.05;
			minimum -= margin;
			maximum += margin;
		}
		return QCPRange(minimum, maximum);
	};

	const QCPRange xRange = coordinateRange(true);
	const QCPRange yRange = coordinateRange(false);
	m_plot->xAxis->setLabel(QStringLiteral("x"));
	m_plot->yAxis->setLabel(QStringLiteral("y"));
	if (m_plot->plottableCount() == 1) {
		m_plot->xAxis->setRange(xRange);
		m_plot->yAxis->setRange(yRange);
	} else {
		m_plot->xAxis->setRange(qMin(m_plot->xAxis->range().lower, xRange.lower),
							qMax(m_plot->xAxis->range().upper, xRange.upper));
		m_plot->yAxis->setRange(qMin(m_plot->yAxis->range().lower, yRange.lower),
							qMax(m_plot->yAxis->range().upper, yRange.upper));
	}
	m_plot->replot();
}
