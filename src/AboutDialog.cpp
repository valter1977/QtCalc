#include "AboutDialog.h"
#include "AppMetadata.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

AboutDialog::AboutDialog(QWidget *parent) : QDialog(parent) {
    const QString applicationName = QString::fromUtf8(AppMetadata::name);
    setWindowTitle(tr("About %1").arg(applicationName));
    setWindowIcon(QIcon(QStringLiteral(":/icons/calculator.png")));

    QHBoxLayout *contentLayout = new QHBoxLayout;
    QLabel *iconLabel = new QLabel(this);
    iconLabel->setObjectName(QStringLiteral("aboutIconLabel"));
    iconLabel->setPixmap(QPixmap(QStringLiteral(":/icons/calculator.png"))
                             .scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    contentLayout->addWidget(iconLabel);

    QVBoxLayout *detailsLayout = new QVBoxLayout;
    QLabel *nameLabel = new QLabel(applicationName, this);
    nameLabel->setObjectName(QStringLiteral("applicationNameLabel"));
    QFont nameFont = nameLabel->font();
    nameFont.setBold(true);
    nameLabel->setFont(nameFont);
    detailsLayout->addWidget(nameLabel);
    QLabel *versionLabel = new QLabel(
        tr("Version %1").arg(QString::fromUtf8(AppMetadata::version)), this);
    versionLabel->setObjectName(QStringLiteral("versionLabel"));
    detailsLayout->addWidget(versionLabel);
    QLabel *copyrightLabel = new QLabel(QString::fromUtf8(AppMetadata::copyright), this);
    copyrightLabel->setObjectName(QStringLiteral("copyrightLabel"));
    detailsLayout->addWidget(copyrightLabel);
    QLabel *licenseLabel = new QLabel(
        tr("License: %1").arg(QString::fromUtf8(AppMetadata::license)), this);
    licenseLabel->setObjectName(QStringLiteral("licenseLabel"));
    detailsLayout->addWidget(licenseLabel);

    QLabel *homepageLabel = new QLabel(
        QStringLiteral("<a href=\"%1\">%1</a>").arg(QString::fromUtf8(AppMetadata::homepageUrl)), this);
    homepageLabel->setObjectName(QStringLiteral("homepageLabel"));
    homepageLabel->setOpenExternalLinks(true);
    detailsLayout->addWidget(homepageLabel);
    contentLayout->addLayout(detailsLayout);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(contentLayout);
    QDialogButtonBox *buttonBox = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttonBox->button(QDialogButtonBox::Close)->setText(tr("Close"));
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::accept);
    layout->addWidget(buttonBox);
}
