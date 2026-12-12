#ifndef FUNCTIONS_DIALOG_H
#define FUNCTIONS_DIALOG_H

#include "FunctionRegistry.h"

#include <QDialog>
#include <QMap>

class QTableWidget;

class FunctionsDialog : public QDialog {
	Q_OBJECT

public:
	explicit FunctionsDialog(const QMap<QString, FunctionDefinition> &functions,
							 QWidget *parent = nullptr);

	QTableWidget *functionsTable() const { return m_functionsTable; }

private:
	QTableWidget *m_functionsTable = nullptr;
};

#endif
