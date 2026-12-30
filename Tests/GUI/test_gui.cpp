/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include <QtTest>
#include <QAbstractButton>
#include <QMessageBox>
#include <QScreen>

#include "core.h"
#include "mainwindow.h"
#include "tablewidget.h"

static const char* const FILE_1 = "/tmp/ABCD1234567.mov";
static const char* const FILE_2 = "/tmp/other.mov";
static const char* const FILE_3 = "/tmp/WXYZ1234567.mov";

//---------------------------------------------------------------------------
// Compare the content of the table with the opened files, return the first difference
static QString Difference(TableWidget& Table, Core& C)
{
    FileList Files = *C.Get_Files();
    if(Table.rowCount() != Files.size())
        return QString("%1 rows").arg(Table.rowCount());

    for(int Row = 0; Row < Table.rowCount(); Row++)
    {
        for(int Col = 0; Col < Table.columnCount(); Col++)
            if(!Table.item(Row, Col))
                return QString("Row %1 has no item in column %2").arg(Row).arg(Col);

        QString Name = Table.item(Row, FILE_COLUMN)->text();
        if(!Files.contains(Name))
            return QString("Row %1 has an unexpected file: ").arg(Row) + Name;
        File Current = Files.take(Name);

        QString Registry = Table.item(Row, REGISTRY_COLUMN)->text();
        QString Value = Table.item(Row, VALUE_COLUMN)->text();
        if(!Current.MetaData.contains(Registry) || Current.MetaData.value(Registry) != Value)
            return Name + " has a wrong value: " + Registry + "=" + Value;

        for(int Col = 0; Col < Table.columnCount(); Col++)
            if(Table.item(Row, Col)->font().bold() != Current.Modified)
                return Name + QString(" has a wrong state in column %1").arg(Col);

        if(Row && Table.isSortingEnabled())
        {
            int Col = Table.horizontalHeader()->sortIndicatorSection();
            bool Ascending = Table.horizontalHeader()->sortIndicatorOrder() == Qt::AscendingOrder;
            QString Previous = Table.item(Row - 1, Col)->text();
            QString Next = Table.item(Row, Col)->text();
            if(Ascending ? Previous > Next : Previous < Next)
                return QString("Row %1 is not sorted").arg(Row);
        }
    }

    return QString();
}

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

    void Table_Sorted_data()
    {
        QTest::addColumn<int>("Column");
        QTest::addColumn<int>("Order");

        QTest::newRow("file name, ascending") << (int)FILE_COLUMN << (int)Qt::AscendingOrder;
        QTest::newRow("file name, descending") << (int)FILE_COLUMN << (int)Qt::DescendingOrder;
        QTest::newRow("registry, ascending") << (int)REGISTRY_COLUMN << (int)Qt::AscendingOrder;
        QTest::newRow("registry, descending") << (int)REGISTRY_COLUMN << (int)Qt::DescendingOrder;
        QTest::newRow("value, ascending") << (int)VALUE_COLUMN << (int)Qt::AscendingOrder;
        QTest::newRow("value, descending") << (int)VALUE_COLUMN << (int)Qt::DescendingOrder;
    }

    // Cells of new files were set in the wrong rows
    void Table_Sorted()
    {
        QFETCH(int, Column);
        QFETCH(int, Order);

        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        Table.setSortingEnabled(true);
        Table.sortByColumn(Column, (Qt::SortOrder)Order);

        C.Dummy_Handler(FILE_1);
        C.Dummy_Handler(FILE_2);
        Table.Update_Table();
        QCOMPARE(Difference(Table, C), QString());

        C.Dummy_Handler(FILE_3);
        C.Dummy_Handler("/tmp/AAAA1234567.mov");
        C.Dummy_Handler("/a.mov");
        C.Dummy_Handler("/z.mov");
        (*C.Get_Files())[FILE_1].Modified = false;
        (*C.Get_Files())[FILE_2].Modified = true;
        Table.Update_Table();
        QCOMPARE(Difference(Table, C), QString());

        C.Get_Files()->remove(FILE_1);
        C.Get_Files()->remove("/a.mov");
        C.Dummy_Handler("/tmp/BBBB1234567.mov");
        Table.Update_Table();
        QCOMPARE(Difference(Table, C), QString());

        QVERIFY(Table.isSortingEnabled());
        QCOMPARE(Table.horizontalHeader()->sortIndicatorSection(), Column);
        QCOMPARE((int)Table.horizontalHeader()->sortIndicatorOrder(), Order);
    }

    void Edit_Sorted_data()
    {
        Table_Sorted_data();
    }

    // The row was moved by the first modified cell, next ones were in the wrong row
    void Edit_Sorted()
    {
        QFETCH(int, Column);
        QFETCH(int, Order);

        const char* const Names[] = { "/1.mov", "/2.mov", "/3.mov" };
        for(int Pos = 0; Pos < 3; Pos++)
        {
            Core C;
            TableWidget Table(0);
            Table.Setup(&C);
            for(int Pos2 = 0; Pos2 < 3; Pos2++)
            {
                C.Dummy_Handler(Names[Pos2]);
                C.Get_MetaData(Names[Pos2])->insert("ad-id.org", QString("AAAA000000%1").arg(Pos2));
                C.Get_MetaData(Names[Pos2])->insert("other", QString("Z%1").arg(3 - Pos2));
                C.Get_MetaData(Names[Pos2])->insert("0", QString("0%1").arg(Pos2));
            }
            Table.Update_Table();
            Table.setSortingEnabled(true);
            Table.sortByColumn(Column, (Qt::SortOrder)Order);
            QCOMPARE(Difference(Table, C), QString());

            const char* const Registries[] = { "other", "0", "ad-id.org" };
            for(int Pos2 = 0; Pos2 < 3; Pos2++)
            {
                QVERIFY(Edit(Table, Names[Pos], REGISTRY_COLUMN, Registries[Pos2]));
                QCOMPARE(Difference(Table, C), QString());
                QCOMPARE(Table.item(Row(Table, Names[Pos]), REGISTRY_COLUMN)->text(), QString(Registries[Pos2]));
            }

            const char* const Values[] = { "ZZZZ1234567", "AAAA0000000" };
            for(int Pos2 = 0; Pos2 < 2; Pos2++)
            {
                QVERIFY(Edit(Table, Names[Pos], VALUE_COLUMN, Values[Pos2]));
                QCOMPARE(C.Get_MetaData(Names[Pos])->value("ad-id.org"), QString(Values[Pos2]));
                QVERIFY(C.Get_Files()->value(Names[Pos]).Modified);
                QCOMPARE(Difference(Table, C), QString());
            }
        }
    }

    // Delegates were never deleted
    void Table_Delegates_Deleted()
    {
        Core C;
        TableWidget* Table = new TableWidget(0);
        Table->Setup(&C);
        QPointer<QAbstractItemDelegate> Registry = Table->itemDelegateForColumn(REGISTRY_COLUMN);
        QPointer<QAbstractItemDelegate> Value = Table->itemDelegateForColumn(VALUE_COLUMN);
        QVERIFY(Registry && Value);
        delete Table;
        QVERIFY(!Registry && !Value);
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
    // With old versions of Qt, the content of the editor is committed when the focus is lost, even if it is not valid
    void Value_Editor_Invalid()
    {
        Core C;
        TableWidget Table(0);
        Table.Setup(&C);
        C.Dummy_Handler(FILE_2);
        Table.Update_Table();

        QVERIFY(Edit(Table, FILE_2, VALUE_COLUMN, "ABC"));
        QCOMPARE(C.Get_MetaData(FILE_2)->value("ad-id.org"), QString());
        QVERIFY(!C.Get_Files()->value(FILE_2).Modified);
        QCOMPARE(Difference(Table, C), QString());

        QVERIFY(Edit(Table, FILE_2, VALUE_COLUMN, "ABCD1234567"));
        QCOMPARE(C.Get_MetaData(FILE_2)->value("ad-id.org"), QString("ABCD1234567"));
        QVERIFY(C.Get_Files()->value(FILE_2).Modified);
        QCOMPARE(Difference(Table, C), QString());
    }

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

    // Menu was not at the position of the mouse, the size of the headers was ignored
    void Context_Menu()
    {
        MainWindow Window;
        Window.show();
        TableWidget* Table = Window.findChild<TableWidget*>();
        QVERIFY(Table);

        const QPoint Pos(30, 40);
        const QPoint Global_Pos = Table->viewport()->mapToGlobal(Pos);
        Menu_Pos = QPoint();
        QTimer::singleShot(0, this, SLOT(Close_Menu()));
        QContextMenuEvent Event(QContextMenuEvent::Mouse, Pos, Global_Pos);
        QApplication::sendEvent(Table->viewport(), &Event);
        QCOMPARE(Menu_Pos, Global_Pos);
    }

    // Files from the command line were ignored
    void Open_Files()
    {
        QTemporaryDir Dir;
        const QString Path = QDir(Dir.path()).canonicalPath();
        QStringList Names;
        Names << "a.mov" << "b c#%20.mov" << QString::fromUtf8("d/\xC3\xA9.mov") << "d/e.mov";
        QVERIFY(QDir(Path).mkdir("d"));
        for(int Pos = 0; Pos < Names.size(); Pos++)
        {
            QFile F(Path + "/" + Names[Pos]);
            QVERIFY(F.open(QIODevice::WriteOnly));
        }

        const QString Current = QDir::currentPath();
        QVERIFY(QDir::setCurrent(Path));
        MainWindow Window;
        Window.Open_Files(QStringList() << "a.mov" << "./a.mov" << Path + "/a.mov" // Same file
            << QUrl::fromLocalFile(Path + "/" + Names[1]).toString(QUrl::FullyEncoded) << "d" << "missing.mov");
        QVERIFY(QDir::setCurrent(Current));

        TableWidget* Table = Window.findChild<TableWidget*>();
        QVERIFY(Table);
        QCOMPARE(Table->rowCount(), Names.size());
        for(int Pos = 0; Pos < Names.size(); Pos++)
            QVERIFY(Row(*Table, Path + "/" + Names[Pos]) >= 0);
    }

    void Help()
    {
        MainWindow Window;
        Dialog_Size = QSize();
        QTimer::singleShot(0, this, SLOT(Close_Dialog()));
        QVERIFY(QMetaObject::invokeMethod(&Window, "on_Menu_Help_Help_triggered"));

        const QSize Screen = QApplication::primaryScreen()->size();
        QVERIFY(Dialog_Size.width() > Screen.width() / 2);
        QVERIFY(Dialog_Size.width() < Screen.width());
        QVERIFY(Dialog_Size.height() < Screen.height());
    }

    // Dialogs were kept in memory up to the end
    void Dialogs_Deleted()
    {
        MainWindow Window;
        const char* const Slots[] = { "on_Menu_Help_Help_triggered", "on_Menu_Help_About_triggered" };
        for(int Pos = 0; Pos < 2; Pos++)
        {
            Dialog_Size = QSize();
            QTimer::singleShot(0, this, SLOT(Close_Dialog()));
            QVERIFY(QMetaObject::invokeMethod(&Window, Slots[Pos]));
            QVERIFY(!Dialog_Size.isEmpty());
            QVERIFY(Window.findChildren<QDialog*>().isEmpty());
        }
    }

public slots:
    void Close_Menu()
    {
        QWidget* Menu = QApplication::activePopupWidget();
        if(Menu)
        {
            Menu_Pos = Menu->pos();
            Menu->close();
        }
        else
            QTimer::singleShot(10, this, SLOT(Close_Menu()));
    }

    void Close_Dialog()
    {
        QWidget* Dialog = QApplication::activeModalWidget();
        if(Dialog)
        {
            Dialog_Size = Dialog->size();
            Dialog->close();
        }
        else
            QTimer::singleShot(10, this, SLOT(Close_Dialog()));
    }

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
    static int Row(TableWidget& Table, const QString& Name)
    {
        QList<QTableWidgetItem*> Items = Table.findItems(Name, Qt::MatchExactly);
        return Items.size() == 1 ? Items[0]->row() : -1;
    }

    // Same calls as when the user edits a cell
    static bool Edit(TableWidget& Table, const QString& Name, int Column, const QString& Text)
    {
        QModelIndex Index = Table.model()->index(Row(Table, Name), Column);
        QAbstractItemDelegate* Delegate = Table.itemDelegateForColumn(Column);
        if(!Index.isValid() || !Delegate)
            return false;

        QScopedPointer<QWidget> Editor(Delegate->createEditor(0, QStyleOptionViewItem(), Index));
        Delegate->setEditorData(Editor.data(), Index);
        if(QComboBox* ComboBox = qobject_cast<QComboBox*>(Editor.data()))
            ComboBox->setCurrentIndex(ComboBox->findText(Text));
        else if(QLineEdit* LineEdit = qobject_cast<QLineEdit*>(Editor.data()))
            LineEdit->setText(Text);
        Delegate->setModelData(Editor.data(), Table.model(), Index);
        return true;
    }

    QList<QMessageBox::StandardButton> Answers;
    QSize Dialog_Size;
    QPoint Menu_Pos;
};

QTEST_MAIN(Tests)
#include "test_gui.moc"
