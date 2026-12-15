#include "PlotDialog.h"

#include "qcustomplot.h"

#include <QAction>
#include <QAbstractButton>
#include <QColor>
#include <QFileDialog>
#include <QMessageBox>
#include <QPen>
#include <QResizeEvent>
#include <QToolBar>
#include <QVBoxLayout>
#include <QtMath>

#include "ThemedSvgIconEngine.h"

#include <cmath>

PlotDialog::PlotDialog(QWidget *parent)
	: QDialog(parent) {
	setWindowTitle(tr("Plot"));
	resize(480, 480);

	m_plot = new QCustomPlot(this);
	m_plot->plotLayout()->insertRow(0);
	m_plot->plotLayout()->setRowStretchFactor(0, 0.001);
	m_plot->plotLayout()->setRowStretchFactor(1, 1.0);
	m_plot->plotLayout()->addElement(0, 0, m_plot->legend);
	m_plot->legend->setVisible(true);
	m_plot->legend->setBorderPen(Qt::NoPen);
	m_plot->xAxis->setLabel("x");
	m_plot->yAxis->setLabel("y");
	m_plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

	QLocale locale(QLocale::C);
	locale.setNumberOptions(QLocale::OmitGroupSeparator);
	m_plot->setLocale(locale);

	connect(m_plot->xAxis, static_cast<void (QCPAxis::*)(const QCPRange &)>(&QCPAxis::rangeChanged),
			this, [this](const QCPRange &range) { preserveEqualScaleAfterXAxisChange(range); });
	connect(m_plot->yAxis, static_cast<void (QCPAxis::*)(const QCPRange &)>(&QCPAxis::rangeChanged),
			this, [this](const QCPRange &range) { preserveEqualScaleAfterYAxisChange(range); });

	m_toolbar = new QToolBar(tr("Plot Toolbar"), this);
	m_toolbar->setMovable(false);
	m_toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

	m_equalScaleAction = m_toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/circle.svg")),
											  tr("Equal Scale"));
	m_equalScaleAction->setToolTip(tr("Use equal scale units on both axes"));
	m_equalScaleAction->setCheckable(true);
	connect(m_equalScaleAction, &QAction::toggled,
			this, &PlotDialog::enableEqualScale);

	m_saveImageAction = m_toolbar->addAction(ThemedIcon::fromResource(QStringLiteral(":/icons/save.svg")),
											 tr("Save Image"));
	m_saveImageAction->setToolTip(tr("Save the displayed chart as an image"));
	connect(m_saveImageAction, &QAction::triggered,
			this, &PlotDialog::saveDisplayedChart);

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	layout->addWidget(m_toolbar);
	layout->addWidget(m_plot);
}

void PlotDialog::clearPlots() {
	if (m_equalScaleAction != nullptr) {
		m_equalScaleAction->setChecked(false);
	}
	m_equalScaleEnabled = false;
	m_havePlotBounds = false;
	m_havePlotYBounds = false;
	if (m_plot->plottableCount() == 0) {
		m_plot->xAxis->setRange(-1.0, 1.0);
		m_plot->yAxis->setRange(-1.0, 1.0);
		m_plot->replot();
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
	expandPlotBounds(minimum, maximum, points);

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

	disableEqualScaleAndAutoscale();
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
	expandPlotBounds(points);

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
	disableEqualScaleAndAutoscale();
}

void PlotDialog::enableEqualScale(bool enabled) {
	m_equalScaleEnabled = enabled;
	if (!enabled) {
		disableEqualScaleAndAutoscale();
		return;
	}
	applyEqualScaleRanges();
}

void PlotDialog::applyEqualScaleRanges() {
	if (!m_equalScaleEnabled || m_plot == nullptr) {
		return;
	}

	double minimumX = m_plot->xAxis->range().lower;
	double maximumX = m_plot->xAxis->range().upper;
	double minimumY = m_plot->yAxis->range().lower;
	double maximumY = m_plot->yAxis->range().upper;

	if (m_havePlotBounds) {
		minimumX = m_plotMinimumX;
		maximumX = m_plotMaximumX;
		minimumY = m_plotMinimumY;
		maximumY = m_plotMaximumY;

		const double xSpan = maximumX - minimumX;
		const double ySpan = maximumY - minimumY;
		const double xMargin = xSpan > 0.0 ? xSpan * 0.05 : 1.0;
		const double yMargin = ySpan > 0.0 ? ySpan * 0.05 : 1.0;
		minimumX -= xMargin;
		maximumX += xMargin;
		minimumY -= yMargin;
		maximumY += yMargin;
	}

	const double xSpan = qMax(maximumX - minimumX, 1e-12);
	const double ySpan = qMax(maximumY - minimumY, 1e-12);
	const QRect axisRect = m_plot->axisRect()->rect();
	const double width = qMax(axisRect.width(), 1);
	const double height = qMax(axisRect.height(), 1);
	const double pixelsPerUnit = qMin(width / xSpan, height / ySpan);

	const double equalXSpan = width / pixelsPerUnit;
	const double equalYSpan = height / pixelsPerUnit;
	const double centerX = (minimumX + maximumX) * 0.5;
	const double centerY = (minimumY + maximumY) * 0.5;

	m_updatingEqualScale = true;
	m_plot->xAxis->setRange(centerX - equalXSpan * 0.5,
							centerX + equalXSpan * 0.5);
	m_plot->yAxis->setRange(centerY - equalYSpan * 0.5,
							centerY + equalYSpan * 0.5);
	m_updatingEqualScale = false;
	m_plot->replot();
}

void PlotDialog::preserveEqualScaleAfterXAxisChange(const QCPRange &newRange) {
	if (!m_equalScaleEnabled || m_updatingEqualScale || m_plot == nullptr) {
		return;
	}
	const QRect axisRect = m_plot->axisRect()->rect();
	const double width = qMax(axisRect.width(), 1);
	const double height = qMax(axisRect.height(), 1);
	const double xSpan = qMax(qAbs(newRange.size()), 1e-12);
	const double ySpan = height * xSpan / width;
	const double centerY = m_plot->yAxis->range().center();

	m_updatingEqualScale = true;
	m_plot->yAxis->setRange(centerY - ySpan * 0.5,
							centerY + ySpan * 0.5);
	m_updatingEqualScale = false;
}

void PlotDialog::preserveEqualScaleAfterYAxisChange(const QCPRange &newRange) {
	if (!m_equalScaleEnabled || m_updatingEqualScale || m_plot == nullptr) {
		return;
	}
	const QRect axisRect = m_plot->axisRect()->rect();
	const double width = qMax(axisRect.width(), 1);
	const double height = qMax(axisRect.height(), 1);
	const double ySpan = qMax(qAbs(newRange.size()), 1e-12);
	const double xSpan = width * ySpan / height;
	const double centerX = m_plot->xAxis->range().center();

	m_updatingEqualScale = true;
	m_plot->xAxis->setRange(centerX - xSpan * 0.5,
							centerX + xSpan * 0.5);
	m_updatingEqualScale = false;
}

void PlotDialog::disableEqualScaleAndAutoscale() {
	m_equalScaleEnabled = false;
	if (m_equalScaleAction != nullptr && m_equalScaleAction->isChecked()) {
		m_equalScaleAction->setChecked(false);
	}
	if (m_plot != nullptr) {
		m_plot->rescaleAxes();
		m_plot->replot();
	}
}

void PlotDialog::expandPlotBounds(const QList<QPointF> &points) {
	for (const QPointF &point : points) {
		if (!std::isfinite(point.x()) || !std::isfinite(point.y())) {
			continue;
		}
		if (!m_havePlotBounds) {
			m_plotMinimumX = m_plotMaximumX = point.x();
			m_havePlotBounds = true;
		} else {
			m_plotMinimumX = qMin(m_plotMinimumX, point.x());
			m_plotMaximumX = qMax(m_plotMaximumX, point.x());
		}
		if (!m_havePlotYBounds) {
			m_plotMinimumY = m_plotMaximumY = point.y();
			m_havePlotYBounds = true;
		} else {
			m_plotMinimumY = qMin(m_plotMinimumY, point.y());
			m_plotMaximumY = qMax(m_plotMaximumY, point.y());
		}
	}
}

void PlotDialog::expandPlotBounds(double xMinimum, double xMaximum,
								  const QList<QPointF> &points) {
	if (std::isfinite(xMinimum) && std::isfinite(xMaximum)) {
		if (!m_havePlotBounds) {
			m_plotMinimumX = qMin(xMinimum, xMaximum);
			m_plotMaximumX = qMax(xMinimum, xMaximum);
			m_havePlotBounds = true;
		} else {
			m_plotMinimumX = qMin(m_plotMinimumX, qMin(xMinimum, xMaximum));
			m_plotMaximumX = qMax(m_plotMaximumX, qMax(xMinimum, xMaximum));
		}
	}
	for (const QPointF &point : points) {
		if (!std::isfinite(point.y())) {
			continue;
		}
		if (!m_havePlotYBounds) {
			m_plotMinimumY = m_plotMaximumY = point.y();
			m_havePlotYBounds = true;
		} else {
			m_plotMinimumY = qMin(m_plotMinimumY, point.y());
			m_plotMaximumY = qMax(m_plotMaximumY, point.y());
		}
		m_havePlotBounds = true;
	}
}

void PlotDialog::saveDisplayedChart() {
	QString selectedFilter;
	const QString fileName = QFileDialog::getSaveFileName(
		this,
		tr("Save Chart Image"),
		QString(),
		tr("PNG Image (*.png);;JPEG Image (*.jpg *.jpeg);;BMP Image (*.bmp)"),
		&selectedFilter);
	if (fileName.isEmpty()) {
		return;
	}

	bool saved = false;
	QString outputName = fileName;
	const QString lowerName = outputName.toLower();
	if (!lowerName.endsWith(".png") && !lowerName.endsWith(".jpg")
			&& !lowerName.endsWith(".jpeg") && !lowerName.endsWith(".bmp")) {
		if (selectedFilter.contains("*.jpg")) {
			outputName += QStringLiteral(".jpg");
		} else if (selectedFilter.contains("*.bmp")) {
			outputName += QStringLiteral(".bmp");
		} else {
			outputName += QStringLiteral(".png");
		}
	}

	const QString lowerOutputName = outputName.toLower();
	if (lowerOutputName.endsWith(".jpg") || lowerOutputName.endsWith(".jpeg")) {
		saved = m_plot->saveJpg(outputName);
	} else if (lowerOutputName.endsWith(".bmp")) {
		saved = m_plot->saveBmp(outputName);
	} else {
		saved = m_plot->savePng(outputName);
	}

	if (!saved) {
		QMessageBox warning(this);
		warning.setIcon(QMessageBox::Warning);
		warning.setWindowTitle(tr("Save Image"));
		warning.setText(tr("Could not save the displayed chart."));
		warning.setStandardButtons(QMessageBox::Ok);
		warning.button(QMessageBox::Ok)->setText(tr("OK"));
		warning.exec();
	}
}

void PlotDialog::resizeEvent(QResizeEvent *event) {
	QDialog::resizeEvent(event);
	if (m_plot != nullptr) {
		disableEqualScaleAndAutoscale();
	}
}
