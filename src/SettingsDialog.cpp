#include "SettingsDialog.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFontComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget *parent)
	: QDialog(parent), m_editorSettings(EditorSettings::load()) {
	setWindowTitle(QStringLiteral("Settings"));

	QVBoxLayout *layout = new QVBoxLayout(this);

	QGroupBox *fontGroup = new QGroupBox(QStringLiteral("Editor font"), this);
	QVBoxLayout *fontLayout = new QVBoxLayout(fontGroup);
	m_useSystemFont = new QCheckBox(QStringLiteral("Use system font"), fontGroup);
	m_useSystemFont->setObjectName(QStringLiteral("useSystemFontCheckBox"));
	m_useSystemFont->setChecked(m_editorSettings.useSystemFont);
	fontLayout->addWidget(m_useSystemFont);

	QFormLayout *fontForm = new QFormLayout;
	m_fontFamily = new QFontComboBox(fontGroup);
	m_fontFamily->setObjectName(QStringLiteral("fontFamilyComboBox"));
	m_fontFamily->setCurrentFont(QFont(m_editorSettings.fontFamily));
	m_fontSize = new QSpinBox(fontGroup);
	m_fontSize->setObjectName(QStringLiteral("fontSizeSpinBox"));
	m_fontSize->setRange(6, 48);
	m_fontSize->setSuffix(QStringLiteral(" pt"));
	m_fontSize->setValue(m_editorSettings.fontSize);
	fontForm->addRow(QStringLiteral("Family:"), m_fontFamily);
	fontForm->addRow(QStringLiteral("Size:"), m_fontSize);
	fontLayout->addLayout(fontForm);
	layout->addWidget(fontGroup);

	QGroupBox *colorsGroup = new QGroupBox(QStringLiteral("Editor colors"), this);
	QVBoxLayout *colorsLayout = new QVBoxLayout(colorsGroup);
	m_useSystemColors = new QCheckBox(QStringLiteral("Use system default colors"), colorsGroup);
	m_useSystemColors->setObjectName(QStringLiteral("useSystemColorsCheckBox"));
	m_useSystemColors->setChecked(m_editorSettings.useSystemColors);
	colorsLayout->addWidget(m_useSystemColors);

	QFormLayout *colorForm = new QFormLayout;
	m_backgroundColor = new QPushButton(colorsGroup);
	m_backgroundColor->setObjectName(QStringLiteral("backgroundColorButton"));
	updateColorButton(m_backgroundColor, m_editorSettings.backgroundColor);
	m_textColor = new QPushButton(colorsGroup);
	m_textColor->setObjectName(QStringLiteral("textColorButton"));
	updateColorButton(m_textColor, m_editorSettings.textColor);
	colorForm->addRow(QStringLiteral("Background:"), m_backgroundColor);
	colorForm->addRow(QStringLiteral("Text:"), m_textColor);
	colorsLayout->addLayout(colorForm);
	layout->addWidget(colorsGroup);

	QGroupBox *currentLineGroup = new QGroupBox(QStringLiteral("Current line colors"), this);
	QVBoxLayout *currentLineLayout = new QVBoxLayout(currentLineGroup);
	m_useSystemHighlightColors = new QCheckBox(QStringLiteral("Use system highlight colors"), currentLineGroup);
	m_useSystemHighlightColors->setObjectName(QStringLiteral("useSystemHighlightColorsCheckBox"));
	m_useSystemHighlightColors->setChecked(m_editorSettings.useSystemHighlightColors);
	currentLineLayout->addWidget(m_useSystemHighlightColors);

	QFormLayout *currentLineForm = new QFormLayout;
	m_currentLineBackgroundColor = new QPushButton(currentLineGroup);
	m_currentLineBackgroundColor->setObjectName(QStringLiteral("currentLineBackgroundColorButton"));
	updateColorButton(m_currentLineBackgroundColor, m_editorSettings.currentLineBackgroundColor);
	m_currentLineTextColor = new QPushButton(currentLineGroup);
	m_currentLineTextColor->setObjectName(QStringLiteral("currentLineTextColorButton"));
	updateColorButton(m_currentLineTextColor, m_editorSettings.currentLineTextColor);
	currentLineForm->addRow(QStringLiteral("Background:"), m_currentLineBackgroundColor);
	currentLineForm->addRow(QStringLiteral("Text:"), m_currentLineTextColor);
	currentLineLayout->addLayout(currentLineForm);
	layout->addWidget(currentLineGroup);

	auto updateEnabledControls = [this]() {
		const bool customFont = !m_useSystemFont->isChecked();
		m_fontFamily->setEnabled(customFont);
		m_fontSize->setEnabled(customFont);
		m_backgroundColor->setEnabled(!m_useSystemColors->isChecked());
		m_textColor->setEnabled(!m_useSystemColors->isChecked());
		m_currentLineBackgroundColor->setEnabled(!m_useSystemHighlightColors->isChecked());
		m_currentLineTextColor->setEnabled(!m_useSystemHighlightColors->isChecked());
	};
	connect(m_useSystemFont, &QCheckBox::toggled, this, updateEnabledControls);
	connect(m_useSystemColors, &QCheckBox::toggled, this, updateEnabledControls);
	connect(m_useSystemHighlightColors, &QCheckBox::toggled, this, updateEnabledControls);
	updateEnabledControls();

	connect(m_backgroundColor, &QPushButton::clicked, this, [this]() {
		chooseColor(m_backgroundColor, m_editorSettings.backgroundColor);
	});
	connect(m_textColor, &QPushButton::clicked, this, [this]() {
		chooseColor(m_textColor, m_editorSettings.textColor);
	});
	connect(m_currentLineBackgroundColor, &QPushButton::clicked, this, [this]() {
		chooseColor(m_currentLineBackgroundColor, m_editorSettings.currentLineBackgroundColor);
	});
	connect(m_currentLineTextColor, &QPushButton::clicked, this, [this]() {
		chooseColor(m_currentLineTextColor, m_editorSettings.currentLineTextColor);
	});

	QDialogButtonBox *buttons = new QDialogButtonBox(
		QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, this);
	connect(buttons, &QDialogButtonBox::accepted, this, &SettingsDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &SettingsDialog::reject);
	layout->addWidget(buttons);
}

void SettingsDialog::accept() {
	m_editorSettings.useSystemFont = m_useSystemFont->isChecked();
	m_editorSettings.fontFamily = m_fontFamily->currentFont().family();
	m_editorSettings.fontSize = m_fontSize->value();
	m_editorSettings.useSystemColors = m_useSystemColors->isChecked();
	m_editorSettings.useSystemHighlightColors = m_useSystemHighlightColors->isChecked();

	QString errorMessage;
	if (!m_editorSettings.save(&errorMessage)) {
		QMessageBox::warning(this, QStringLiteral("Settings"), errorMessage);
		return;
	}
	QDialog::accept();
}

void SettingsDialog::updateColorButton(QPushButton *button, const QColor &color) {
	const QColor textColor = color.lightness() < 128 ? Qt::white : Qt::black;
	button->setText(color.name(QColor::HexRgb));
	button->setStyleSheet(QStringLiteral("QPushButton { background-color: %1; color: %2; }")
							  .arg(color.name(QColor::HexRgb), textColor.name(QColor::HexRgb)));
}

void SettingsDialog::chooseColor(QPushButton *button, QColor &color) {
	const QColor selectedColor = QColorDialog::getColor(color, this, QStringLiteral("Select color"));
	if (!selectedColor.isValid()) {
		return;
	}
	color = selectedColor;
	updateColorButton(button, color);
}
