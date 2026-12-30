/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include <QDesktopServices>
#include <QApplication>
#if QT_VERSION < 0x050000
#include <QDesktopWidget>
#else
#include <QScreen>
#endif

#include "config.h"
#include "helpdialog.h"
#include "ui_helpdialog.h"

//---------------------------------------------------------------------------
HelpDialog::HelpDialog(QWidget* Parent) : QDialog(Parent), Ui(new Ui::HelpDialog)
{
    Ui->setupUi(this);

#if QT_VERSION < 0x050000
    const QSize Size = QApplication::desktop()->screenGeometry().size();
#else
    const QSize Size = QApplication::primaryScreen()->size();
#endif
    move(Size.width() / 10, Size.height() / 10);
    resize(Size.width() - Size.width() / 10*2, Size.height() / 2);
}

//---------------------------------------------------------------------------
HelpDialog::~HelpDialog()
{
    delete Ui;
}

void HelpDialog::on_Text1_anchorClicked(const QUrl& Link)
{
    if (Link == QUrl("qrc:/Documentation/index.html"))
        Ui->Tab_Widget->setCurrentIndex(0);
    else if (Link == QUrl("qrc:/Documentation/interface.html"))
        Ui->Tab_Widget->setCurrentIndex(1);
    else
        QDesktopServices::openUrl(Link);
}
