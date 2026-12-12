#include "FunctionsDialog.h"

#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

FunctionsDialog::FunctionsDialog(const QMap<QString, FunctionDefinition> &functions,
								 QWidget *parent)
	: QDialog(parent) {
	setWindowTitle(tr("Functions"));
	resize(640, 400);

	QVBoxLayout *layout = new QVBoxLayout(this);
	m_functionsTable = new QTableWidget(functions.size(), 2, this);
	m_functionsTable->setHorizontalHeaderLabels({tr("Function Call Pattern"), tr("Description")});
	m_functionsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
	m_functionsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	m_functionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_functionsTable->setSelectionMode(QAbstractItemView::NoSelection);
	m_functionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

	int row = 0;
	for (auto it = functions.constBegin(); it != functions.constEnd(); ++it, ++row) {
		m_functionsTable->setItem(row, 0, new QTableWidgetItem(it.value().callPattern(it.key())));
		m_functionsTable->setItem(row, 1, new QTableWidgetItem(it.value().description));
	}
	m_functionsTable->resizeColumnToContents(0);
	m_functionsTable->setSortingEnabled(true);
	layout->addWidget(m_functionsTable);

	QPushButton *closeButton = new QPushButton(tr("Close"), this);
	closeButton->setDefault(true);
	layout->addWidget(closeButton, 0, Qt::AlignRight);
	connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}
