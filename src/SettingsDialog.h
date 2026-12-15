#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include "EditorSettings.h"

class QCheckBox;
class QComboBox;
class QFontComboBox;
class QPushButton;
class QSpinBox;

class SettingsDialog : public QDialog {
	Q_OBJECT

public:
	explicit SettingsDialog(QWidget *parent = nullptr);
	void accept() override;

private:
	void updateColorButton(QPushButton *button, const QColor &color);
	void chooseColor(QPushButton *button, QColor &color);

	EditorSettings m_editorSettings;
	QComboBox *m_language = nullptr;
	QCheckBox *m_useSystemFont = nullptr;
	QFontComboBox *m_fontFamily = nullptr;
	QSpinBox *m_fontSize = nullptr;
	QCheckBox *m_useSystemColors = nullptr;
	QPushButton *m_backgroundColor = nullptr;
	QPushButton *m_textColor = nullptr;
	QCheckBox *m_useSystemHighlightColors = nullptr;
	QPushButton *m_currentLineBackgroundColor = nullptr;
	QPushButton *m_currentLineTextColor = nullptr;
};

#endif // SETTINGSDIALOG_H
