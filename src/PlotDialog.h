#ifndef PLOT_DIALOG_H
#define PLOT_DIALOG_H

#include <QDialog>
#include <QFont>
#include <QList>
#include <QPointF>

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
	QCustomPlot *m_plot = nullptr;
};

#endif // PLOT_DIALOG_H
