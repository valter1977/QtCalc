#include "HelpDialog.h"
#include "EditorSettings.h"

#include <QCoreApplication>
#include <QFile>
#include <QFontDatabase>
#include <QPushButton>
#include <QShowEvent>
#include <QTextBrowser>
#include <QTextStream>
#include <QVBoxLayout>
#include "AppMetadata.h"

HelpDialog::HelpDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(QString::fromUtf8(AppMetadata::name));
    setModal(false);
    resize(600, 480);

    QVBoxLayout *layout = new QVBoxLayout(this);

    m_browser = new QTextBrowser(this);
    m_browser->setOpenExternalLinks(true);

    const bool estonian = QCoreApplication::instance()->property("language").toString()
        == QStringLiteral("et");
    QFile file(estonian ? QStringLiteral(":/help/help_et.html") : QStringLiteral(":/help/help.html"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);
        m_browser->setHtml(in.readAll());
    } else {
        m_browser->setHtml(tr("<p><i>Failed to load help documentation.</i></p>"));
    }

    layout->addWidget(m_browser);

    QPushButton *closeBtn = new QPushButton(tr("Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);
}

void HelpDialog::updateEditorFont() {
    const EditorSettings settings = EditorSettings::load();
    QFont editorFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    if (!settings.useSystemFont) {
        editorFont.setPointSize(qBound(6, settings.fontSize, 48));
    }

    QFont browserFont = m_browser->font();
    if (editorFont.pointSize() > 0) {
        browserFont.setPointSize(editorFont.pointSize());
    } else if (editorFont.pixelSize() > 0) {
        browserFont.setPixelSize(editorFont.pixelSize());
    } else {
        browserFont.setPointSize(qBound(6, settings.fontSize, 48));
    }
    m_browser->setFont(browserFont);
}

void HelpDialog::showEvent(QShowEvent *event) {
    updateEditorFont();
    QDialog::showEvent(event);
}
