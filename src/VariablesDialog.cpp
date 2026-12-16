#include "VariablesDialog.h"
#include "EditorSettings.h"
#include "ThemedSvgIconEngine.h"
#include "NumericValue.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QTabWidget>
#include <QLabel>
#include <QStyle>
#include <QFont>
#include <QFontDatabase>

namespace {
class NumericTableWidgetItem : public QTableWidgetItem {
public:
    using QTableWidgetItem::QTableWidgetItem;

    bool operator<(const QTableWidgetItem &other) const override {
        bool thisIsNumber = false;
        bool otherIsNumber = false;
        const double thisValue = text().toDouble(&thisIsNumber);
        const double otherValue = other.text().toDouble(&otherIsNumber);
        if (thisIsNumber && otherIsNumber) {
            return thisValue < otherValue;
        }
        return QTableWidgetItem::operator<(other);
    }
};
}

VariablesDialog::VariablesDialog(const QMap<QString, VariableInfo> &variables,
                                 const QMap<QString, VariableInfo> &constants,
                                 QWidget *parent)
    : QDialog(parent), m_variables(variables), m_constants(constants) {
    setWindowTitle(tr("Variables & Constants"));
    resize(640, 400);
    setupUi();
    populateTables();

    const EditorSettings editorSettings = EditorSettings::load();
    const QString editorFontFamily = editorSettings.useSystemFont
        ? QFontDatabase::systemFont(QFontDatabase::FixedFont).family()
        : editorSettings.fontFamily;
    for (QTableWidget *table : {m_varsTable, m_constsTable}) {
        for (int row = 0; row < table->rowCount(); ++row) {
            for (int column = 0; column < 2; ++column) {
                QTableWidgetItem *item = table->item(row, column);
                if (item) {
                    QFont font = table->font();
                    font.setFamily(editorFontFamily);
                    item->setFont(font);
                }
            }
        }
    }
}

void VariablesDialog::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QTabWidget *tabs = new QTabWidget(this);

    // Tab 1: User Variables
    QWidget *varsTab = new QWidget(this);
    QVBoxLayout *varsLayout = new QVBoxLayout(varsTab);

    m_varsTable = new QTableWidget(0, 3, this);
    m_varsTable->setHorizontalHeaderLabels({tr("Variable Name"), tr("Value"), tr("Description")});
    m_varsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_varsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_varsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_varsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_varsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_varsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    varsLayout->addWidget(m_varsTable);
    tabs->addTab(varsTab, tr("Variables (%1)").arg(m_variables.size()));

    // Tab 2: Built-in Constants
    QWidget *constsTab = new QWidget(this);
    QVBoxLayout *constsLayout = new QVBoxLayout(constsTab);

    m_constsTable = new QTableWidget(0, 3, this);
    m_constsTable->setHorizontalHeaderLabels({tr("Name"), tr("Value"), tr("Description")});
    m_constsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_constsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_constsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_constsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_constsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_constsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    constsLayout->addWidget(m_constsTable);
    tabs->addTab(constsTab, tr("Constants (%1)").arg(m_constants.size()));

    mainLayout->addWidget(tabs);

    // Button Row
    QHBoxLayout *btnLayout = new QHBoxLayout();
    
    m_clearBtn = new QPushButton(tr("Clear Variables"), this);
    m_clearBtn->setIcon(ThemedIcon::fromResource(QStringLiteral(":/icons/clear.svg")));
    m_clearBtn->setEnabled(!m_variables.isEmpty());

    m_closeBtn = new QPushButton(tr("Close"), this);
    m_closeBtn->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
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
        tabs->setTabText(0, tr("Variables (%1)").arg(0));
    });

    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::accept);
}

void VariablesDialog::populateTables() {
    m_varsTable->setSortingEnabled(false);
    m_constsTable->setSortingEnabled(false);
    m_varsTable->setRowCount(0);
    int row = 0;
    for (auto it = m_variables.constBegin(); it != m_variables.constEnd(); ++it) {
        m_varsTable->insertRow(row);
        m_varsTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        m_varsTable->setItem(row, 1, new NumericTableWidgetItem(formatNumericValue(it.value().numericValue, 12)));
        m_varsTable->setItem(row, 2, new QTableWidgetItem(it.value().description));
        m_varsTable->item(row, 1)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        ++row;
    }

    m_constsTable->setRowCount(0);
    row = 0;
    for (auto it = m_constants.constBegin(); it != m_constants.constEnd(); ++it) {
        m_constsTable->insertRow(row);
        m_constsTable->setItem(row, 0, new QTableWidgetItem(it.key()));
        m_constsTable->setItem(row, 1, new NumericTableWidgetItem(formatNumericValue(it.value().numericValue, 12)));
        m_constsTable->setItem(row, 2, new QTableWidgetItem(it.value().description));
        m_constsTable->item(row, 1)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        ++row;
    }

    m_varsTable->resizeColumnsToContents();
    m_constsTable->resizeColumnsToContents();
    m_varsTable->setSortingEnabled(true);
    m_constsTable->setSortingEnabled(true);
}
