#include "VariablesDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QTabWidget>
#include <QLabel>

VariablesDialog::VariablesDialog(const QMap<QString, double> &variables,
                                 const QMap<QString, double> &constants,
                                 QWidget *parent)
    : QDialog(parent), m_variables(variables), m_constants(constants) {
    setWindowTitle("Variables & Constants in Memory");
    resize(480, 360);
    setupUi();
    populateTables();
}

void VariablesDialog::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QTabWidget *tabs = new QTabWidget(this);

    // Tab 1: User Variables
    QWidget *varsTab = new QWidget(this);
    QVBoxLayout *varsLayout = new QVBoxLayout(varsTab);

    m_varsTable = new QTableWidget(0, 2, this);
    m_varsTable->setHorizontalHeaderLabels({"Variable Name", "Current Value"});
    m_varsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_varsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_varsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_varsTable->setAlternatingRowColors(true);

    varsLayout->addWidget(m_varsTable);
    tabs->addTab(varsTab, QString("Variables (%1)").arg(m_variables.size()));

    // Tab 2: Built-in Constants
    QWidget *constsTab = new QWidget(this);
    QVBoxLayout *constsLayout = new QVBoxLayout(constsTab);

    m_constsTable = new QTableWidget(0, 2, this);
    m_constsTable->setHorizontalHeaderLabels({"Constant Name", "Value"});
    m_constsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_constsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_constsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_constsTable->setAlternatingRowColors(true);

    constsLayout->addWidget(m_constsTable);
    tabs->addTab(constsTab, QString("Constants (%1)").arg(m_constants.size()));

    mainLayout->addWidget(tabs);

    // Button Row
    QHBoxLayout *btnLayout = new QHBoxLayout();
    
    m_clearBtn = new QPushButton("Clear Variables", this);
    m_clearBtn->setIcon(QIcon::fromTheme("edit-clear"));
    m_clearBtn->setEnabled(!m_variables.isEmpty());

    m_closeBtn = new QPushButton("Close", this);
    m_closeBtn->setDefault(true);

    btnLayout->addWidget(m_clearBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(m_closeBtn);

    mainLayout->addLayout(btnLayout);

    connect(m_clearBtn, &QPushButton::clicked, this, [this, tabs]() {
        emit clearVariablesRequested();
        m_variables.clear();
        populateTables();
        m_clearBtn->setEnabled(false);
        tabs->setTabText(0, "Variables (0)");
    });

    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void VariablesDialog::populateTables() {
    // Populate user variables table
    m_varsTable->setRowCount(0);
    int row = 0;
    for (auto it = m_variables.constBegin(); it != m_variables.constEnd(); ++it) {
        m_varsTable->insertRow(row);
        QTableWidgetItem *nameItem = new QTableWidgetItem(it.key());
        QTableWidgetItem *valItem = new QTableWidgetItem(QString::number(it.value(), 'g', 12));
        nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        valItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        
        m_varsTable->setItem(row, 0, nameItem);
        m_varsTable->setItem(row, 1, valItem);
        row++;
    }

    // Populate built-in constants table
    m_constsTable->setRowCount(0);
    row = 0;
    for (auto it = m_constants.constBegin(); it != m_constants.constEnd(); ++it) {
        m_constsTable->insertRow(row);
        QTableWidgetItem *nameItem = new QTableWidgetItem(it.key());
        QTableWidgetItem *valItem = new QTableWidgetItem(QString::number(it.value(), 'g', 12));
        nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        valItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        m_constsTable->setItem(row, 0, nameItem);
        m_constsTable->setItem(row, 1, valItem);
        row++;
    }
}
