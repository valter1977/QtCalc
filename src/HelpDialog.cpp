#include "HelpDialog.h"
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QPushButton>
#include <QFile>
#include <QTextStream>

HelpDialog::HelpDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Calculator Functions & Documentation");
    resize(600, 480);

    QVBoxLayout *layout = new QVBoxLayout(this);

    QTextBrowser *browser = new QTextBrowser(this);
    browser->setOpenExternalLinks(true);

    QFile file(QStringLiteral(":/help.html"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        browser->setHtml(in.readAll());
    } else {
        browser->setHtml("<p><i>Failed to load help documentation.</i></p>");
    }

    layout->addWidget(browser);

    QPushButton *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);
}
