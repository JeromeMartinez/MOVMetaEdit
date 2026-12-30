/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include <QtTest>
#include <QAbstractButton>
#include <QMessageBox>

#include "core.h"
#include "mainwindow.h"
#include "tablewidget.h"

static const char* const FILE_1 = "/tmp/ABCD1234567.mov";
static const char* const FILE_2 = "/tmp/other.mov";
static const char* const FILE_3 = "/tmp/WXYZ1234567.mov";

//---------------------------------------------------------------------------
class ComboBoxDelegate_Public : public ComboBoxDelegate
{
public:
    ComboBoxDelegate_Public(Core* C) : ComboBoxDelegate(0, C) {}
    using ComboBoxDelegate::createEditor;
    using ComboBoxDelegate::setEditorData;
    using ComboBoxDelegate::setModelData;
};

//---------------------------------------------------------------------------
class Tests : public QObject
{
    Q_OBJECT

private slots:
    void AdId_Validator_data()
    {
        QTest::addColumn<QString>("Input");
        QTest::addColumn<int>("State");

        QTest::newRow("empty") << "" << (int)QValidator::Intermediate;
        QTest::newRow("10") << "ABCD123456" << (int)QValidator::Intermediate;
        QTest::newRow("11") << "ABCD1234567" << (int)QValidator::Acceptable;
        QTest::newRow("12") << "ABCD1234567H" << (int)QValidator::Acceptable;
        QTest::newRow("13") << "ABCD1234567HH" << (int)QValidator::Invalid;
        QTest::newRow("lowercase") << "abcd1234567" << (int)QValidator::Invalid;
        QTest::newRow("symbol") << "ABCD-123456" << (int)QValidator::Invalid;
    }

    void AdId_Validator()
    {
        QFETCH(QString, Input);
        QFETCH(int, State);

        int Pos = 0;
        QCOMPARE((int)AdIdValidator().validate(Input, Pos), State);
    }

    void Core_AdId_From_File_Name()
    {
        Core C;
        C.Dummy_Handler(FILE_1);
        C.Dummy_Handler(FILE_2);

        QCOMPARE(C.Files_Count(), (size_t)2);
        QCOMPARE(C.Get_MetaData(FILE_1)->value("ad-id.org"), QString("ABCD1234567"));
        QVERIFY(C.Get_Files()->value(FILE_1).Modified);
        QCOMPARE(C.Get_MetaData(FILE_2)->value("ad-id.org"), QString());
        QVERIFY(!C.Get_Files()->value(FILE_2).Modified);
        QVERIFY(!C.Get_MetaData("/tmp/missing.mov"));
        QCOMPARE(C.Open_Files("/nonexistent/missing.mov"), (size_t)0);
    }

    // Opening again a file was dropping its modifications
    void Core_Open_Again()
    {
        Core C;
        C.Dummy_Handler(FILE_2);
        C.Get_MetaData(FILE_2)->insert("ad-id.org", "EFGH1234567");
        (*C.Get_Files())[FILE_2].Modified = true;
        C.Dummy_Handler(FILE_2);

        QCOMPARE(C.Get_MetaData(FILE_2)->value("ad-id.org"), QString("EFGH1234567"));
        QVERIFY(C.Get_Files()->value(FILE_2).Modified);
    }

    void Table_Update()
    {
        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        C.Dummy_Handler(FILE_1);
        C.Dummy_Handler(FILE_2);
        Table.Update_Table();

        QCOMPARE(Table.rowCount(), 2);
        QCOMPARE(Table.item(0, VALUE_COLUMN)->text(), QString("ABCD1234567"));
        QVERIFY(Table.item(0, FILE_COLUMN)->font().bold());
        QVERIFY(!Table.item(1, FILE_COLUMN)->font().bold());

        C.Get_Files()->remove(FILE_1);
        Table.Update_Table();
        QCOMPARE(Table.rowCount(), 1);
        QCOMPARE(Table.item(0, FILE_COLUMN)->text(), QString(FILE_2));
    }

    // Row just after the last one was accepted
    void Table_Set_Modified_Out_Of_Range()
    {
        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        Table.Set_Modified(0);
        Table.Set_Modified(-1);
    }

    // Width of the last column was computed from the one of the second column
    void Table_Resize()
    {
        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        Table.setColumnWidth(0, 500);
        Table.setColumnWidth(1, 100);
        Table.setColumnWidth(2, 400);

        QResizeEvent Event(QSize(2000, 500), QSize(1000, 500));
        Table.resizeEvent(&Event);
        QCOMPARE(Table.columnWidth(0), 1000);
        QCOMPARE(Table.columnWidth(1), 200);
        QCOMPARE(Table.columnWidth(2), 800);
    }

    // Editor was always starting with the first registry
    void Registry_Editor()
    {
        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        C.Dummy_Handler(FILE_1);
        C.Get_MetaData(FILE_1)->insert("other", "Value");
        Table.Update_Table();
        Table.item(0, REGISTRY_COLUMN)->setText("other");

        ComboBoxDelegate_Public Delegate(&C);
        QModelIndex Index = Table.model()->index(0, REGISTRY_COLUMN);
        QScopedPointer<QWidget> Editor(Delegate.createEditor(0, QStyleOptionViewItem(), Index));
        Delegate.setEditorData(Editor.data(), Index);
        Delegate.setModelData(Editor.data(), Table.model(), Index);
        QCOMPARE(Table.item(0, REGISTRY_COLUMN)->text(), QString("other"));
        QCOMPARE(Table.item(0, VALUE_COLUMN)->text(), QString("Value"));

        // File not in the list (was a crash)
        C.Get_Files()->clear();
        Delegate.setEditorData(Editor.data(), Index);
        Delegate.setModelData(Editor.data(), Table.model(), Index);
    }

    // After a cancel, files already closed were still in the table
    void Close_Cancel()
    {
        QTemporaryDir Dir;
        QList<QUrl> Urls;
        const char* const Names[] = { FILE_1, FILE_2, FILE_3 };
        for(int Pos = 0; Pos < 3; Pos++)
        {
            QString Name = Dir.path() + "/" + QFileInfo(Names[Pos]).fileName();
            QFile F(Name);
            QVERIFY(F.open(QIODevice::WriteOnly));
            Urls.append(QUrl::fromLocalFile(Name));
        }

        MainWindow Window;
        QMimeData Data;
        Data.setUrls(Urls);
        QDragEnterEvent Enter(QPoint(0, 0), Qt::CopyAction, &Data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&Window, &Enter);
        QDropEvent Event(QPointF(0, 0), Qt::CopyAction, &Data, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(&Window, &Event);

        TableWidget* Table = Window.findChild<TableWidget*>();
        QVERIFY(Table);
        QCOMPARE(Table->rowCount(), 3);

        Table->selectAll();
        Answers << QMessageBox::Yes << QMessageBox::Cancel;
        QTimer::singleShot(0, this, SLOT(Answer()));
        QVERIFY(QMetaObject::invokeMethod(&Window, "on_Menu_File_Close_triggered"));
        QVERIFY(Answers.isEmpty());
        QVERIFY(Table->rowCount() < 3);
        QVERIFY(Table->rowCount() > 0);
    }

public slots:
    void Answer()
    {
        QMessageBox* Box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if(Box)
        {
            QMessageBox::StandardButton Button = Answers.takeFirst();
            if(!Answers.isEmpty())
                QTimer::singleShot(0, this, SLOT(Answer()));
            Box->button(Button)->click();
        }
        else
            QTimer::singleShot(10, this, SLOT(Answer()));
    }

private:
    QList<QMessageBox::StandardButton> Answers;
};

QTEST_MAIN(Tests)
#include "test_gui.moc"
