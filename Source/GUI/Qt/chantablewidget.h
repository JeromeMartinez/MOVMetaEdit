/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#pragma once

#include <QItemDelegate>
#include <QTableWidget>
#include <QValidator>
#include <QComboBox>
#include <QDialog>
#include <QString>

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
class ChannelComboBox : public QComboBox
{
    Q_OBJECT

public:
    explicit ChannelComboBox(QWidget* Parent = nullptr);

protected slots:
    void handleHighlighted(int Index);
    void handleActivated(int Index);
    void handleTextEdited();

private:
    QString PreviousText;
    int PreviousCursorPosition;
    int PreviousSelectionStart;
    int PreviousSelectionEnd;
};

//---------------------------------------------------------------------------
class ChannelValidator : public QValidator
{
    Q_OBJECT

public:
    ChannelValidator(QComboBox* Parent, int Column);
    QValidator::State validate(QString& Input, int& Pos) const;

    // Value (codes separated by '+' or special value) of an item of the list, or of names or codes, false if not valid
    static bool Value(const QComboBox* Box, int Column, const QString& Text, QString& Value);

private:
    int Column;
};

//---------------------------------------------------------------------------
class ChannelDelegate : public QItemDelegate
{
    Q_OBJECT

public:
    ChannelDelegate(QObject* Parent=0);

protected:
    QWidget* createEditor(QWidget* Parent,
                          const QStyleOptionViewItem& Option,
                          const QModelIndex& Index) const;

    void updateEditorGeometry(QWidget* Editor,
                              const QStyleOptionViewItem& Option,
                              const QModelIndex& Index) const;

    void setEditorData(QWidget* Editor, const QModelIndex& Index) const;
    void setModelData(QWidget* Editor, QAbstractItemModel* Model, const QModelIndex& Index) const;

private:

signals:
    void Value_Changed(int Row) const;
};

//***************************************************************************
// TableWidget
//***************************************************************************

//---------------------------------------------------------------------------
class ChanTableWidget : public QTableWidget
{
    Q_OBJECT

public:
    enum COLUMNS
    {
        LAYOUT_COLUMN,
        DESC_COLUMN,
        MAX_COLUMN,
    };

    ChanTableWidget(QWidget* Parent);

    void Setup(QString* Channels);
    void Update_Table();

    void resizeEvent(QResizeEvent* Event);

protected slots:
    void On_Value_Changed(int Row);

private:
    QString  Previous;
    QString* Channels;
    int ColumnSize[MAX_COLUMN+1];
    float ColumnSize_Ratio[MAX_COLUMN+1];
};
