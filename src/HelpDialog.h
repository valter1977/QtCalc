#ifndef HELPDIALOG_H
#define HELPDIALOG_H

#include <QDialog>

class QShowEvent;
class QTextBrowser;

class HelpDialog : public QDialog {
    Q_OBJECT
public:
    explicit HelpDialog(QWidget *parent = nullptr);
    void updateEditorFont();

protected:
    void showEvent(QShowEvent *event) override;

private:
    QTextBrowser *m_browser = nullptr;
};

#endif // HELPDIALOG_H
