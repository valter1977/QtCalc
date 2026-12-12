#ifndef PLOT_DIALOG_H
#define PLOT_DIALOG_H

#include <QDialog>
#include <QFont>
#include <QList>
#include <QPointF>

class QAction;
class QCPRange;
class QResizeEvent;
class QToolBar;
class QCustomPlot;

class PlotDialog : public QDialog {
	Q_OBJECT

public:
	explicit PlotDialog(QWidget *parent = nullptr);

	void clearPlots();
	void setPlotFont(const QFont &font);
	void addPlot(const QString &expression,
				 const QString &variableName,
				 double minimum,
				 double maximum,
				 const QList<QPointF> &points);
	void addParametricPlot(const QString &xExpression,
					   const QString &yExpression,
					   const QList<QPointF> &points);

private:
	void enableEqualScale(bool enabled);
	void saveDisplayedChart();
	void disableEqualScaleAndAutoscale();
	void expandPlotBounds(const QList<QPointF> &points);
	void expandPlotBounds(double xMinimum, double xMaximum, const QList<QPointF> &points);
	void applyEqualScaleRanges();
	void preserveEqualScaleAfterXAxisChange(const QCPRange &newRange);
	void preserveEqualScaleAfterYAxisChange(const QCPRange &newRange);

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	QCustomPlot *m_plot = nullptr;
	QToolBar *m_toolbar = nullptr;
	QAction *m_equalScaleAction = nullptr;
	QAction *m_saveImageAction = nullptr;
	bool m_equalScaleEnabled = false;
	bool m_updatingEqualScale = false;
	bool m_havePlotBounds = false;
	bool m_havePlotYBounds = false;
	double m_plotMinimumX = 0.0;
	double m_plotMaximumX = 0.0;
	double m_plotMinimumY = 0.0;
	double m_plotMaximumY = 0.0;
};

#endif // PLOT_DIALOG_H
