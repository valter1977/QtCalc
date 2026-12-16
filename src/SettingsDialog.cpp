#include "SettingsDialog.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QFontComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(QWidget *parent)
	: QDialog(parent), m_editorSettings(EditorSettings::load()) {
	setWindowTitle(tr("Settings"));

	QVBoxLayout *layout = new QVBoxLayout(this);

	QGroupBox *applicationGroup = new QGroupBox(tr("Application"), this);
	QFormLayout *applicationForm = new QFormLayout(applicationGroup);
	m_language = new QComboBox(applicationGroup);
	m_language->setObjectName(QStringLiteral("languageComboBox"));
	m_language->addItem(tr("English"), QStringLiteral("en"));
	m_language->addItem(tr("Estonian"), QStringLiteral("et"));
	QSettings settings;
	const int languageIndex = m_language->findData(
		settings.value(QStringLiteral("language"), QStringLiteral("en")));
	m_language->setCurrentIndex(languageIndex < 0 ? 0 : languageIndex);
	applicationForm->addRow(tr("Language:"), m_language);
	QLabel *languageRestartNotice = new QLabel(
		tr("Language changes take effect after restarting QtCalc"), applicationGroup);
	languageRestartNotice->setAlignment(Qt::AlignCenter);
	applicationForm->addRow(languageRestartNotice);
	layout->addWidget(applicationGroup);

	QGroupBox *fontGroup = new QGroupBox(tr("Editor font"), this);
	QVBoxLayout *fontLayout = new QVBoxLayout(fontGroup);
	m_useSystemFont = new QCheckBox(tr("Use system font"), fontGroup);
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
	fontForm->addRow(tr("Family:"), m_fontFamily);
	fontForm->addRow(tr("Size:"), m_fontSize);
	fontLayout->addLayout(fontForm);
	layout->addWidget(fontGroup);

	QGroupBox *colorsGroup = new QGroupBox(tr("Editor colors"), this);
	QVBoxLayout *colorsLayout = new QVBoxLayout(colorsGroup);
	m_useSystemColors = new QCheckBox(tr("Use system default colors"), colorsGroup);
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
	colorForm->addRow(tr("Background:"), m_backgroundColor);
	colorForm->addRow(tr("Text:"), m_textColor);
	colorsLayout->addLayout(colorForm);
	layout->addWidget(colorsGroup);

	QGroupBox *currentLineGroup = new QGroupBox(tr("Current line colors"), this);
	QVBoxLayout *currentLineLayout = new QVBoxLayout(currentLineGroup);
	m_useSystemHighlightColors = new QCheckBox(tr("Use system highlight colors"), currentLineGroup);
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
	currentLineForm->addRow(tr("Background:"), m_currentLineBackgroundColor);
	currentLineForm->addRow(tr("Text:"), m_currentLineTextColor);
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
	buttons->button(QDialogButtonBox::Ok)->setText(tr("OK"));
	buttons->button(QDialogButtonBox::Cancel)->setText(tr("Cancel"));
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
		QMessageBox warning(this);
		warning.setIcon(QMessageBox::Warning);
		warning.setWindowTitle(tr("Settings"));
		warning.setText(errorMessage);
		warning.setStandardButtons(QMessageBox::Ok);
		warning.button(QMessageBox::Ok)->setText(tr("OK"));
		warning.exec();
		return;
	}

	QSettings settings;
	settings.setValue(QStringLiteral("language"), m_language->currentData());
	settings.sync();
	if (settings.status() != QSettings::NoError) {
		QMessageBox warning(this);
		warning.setIcon(QMessageBox::Warning);
		warning.setWindowTitle(tr("Settings"));
		warning.setText(tr("The language preference could not be saved."));
		warning.setStandardButtons(QMessageBox::Ok);
		warning.button(QMessageBox::Ok)->setText(tr("OK"));
		warning.exec();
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
	const QColor selectedColor = QColorDialog::getColor(color, this, tr("Select color"));
	if (!selectedColor.isValid()) {
		return;
	}
	color = selectedColor;
	updateColorButton(button, color);
}
