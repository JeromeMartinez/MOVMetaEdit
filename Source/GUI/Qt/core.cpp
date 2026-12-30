/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include <QDirIterator>
#include <QStringList>
#include <QFileInfo>
#include <QString>
#include <QPair>
#include <QDir>

#include "tablewidget.h"
#include "core.h"

//---------------------------------------------------------------------------
static Ztring FileName_ToZtring(const QString &FileName)
{
#ifdef UNICODE
    return FileName.toStdWString();
#else
    return FileName.toLocal8Bit().constData();
#endif
}

//---------------------------------------------------------------------------
Core::Core()
{
}

//---------------------------------------------------------------------------
FileInfo Core::Read_Data(const QString &FileName, bool CheckFileName)
{
    FileInfo Current;

    //Paring the file
    Current.H = QSharedPointer<mp4_Handler>(new mp4_Handler());
    Current.H->Open(FileName_ToZtring(FileName));
    if (Current.H->PerFile_Error.str().empty())
        Current.Valid = true;

    //UniversalAdId values
    string idregistry = Current.H->Get("com.universaladid.idregistry");
    string idvalue = Current.H->Get("com.universaladid.idvalue");
    Current.Previous.AdIDRegistry = QString::fromStdString(idregistry);
    Current.Previous.AdIDValue = QString::fromStdString(idvalue);
    Current.Previous.clef = QString::fromStdString(Current.H->Get("clef"));
    Current.Previous.prof = QString::fromStdString(Current.H->Get("prof"));
    Current.Previous.enof = QString::fromStdString(Current.H->Get("enof"));
    Current.Previous.pasp = QString::fromStdString(Current.H->Get("pasp"));
    Current.Previous.wscl = QString::fromStdString(Current.H->Get("wscale"));
    Current.Previous.fiel = QString::fromStdString(Current.H->Get("fiel"));
    Current.Previous.colr = QString::fromStdString(Current.H->Get("colr"));
    Current.Previous.gama = QString::fromStdString(Current.H->Get("gama"));
    Current.Previous.clap = QString::fromStdString(Current.H->Get("clap"));
    Current.Previous.chan = QString::fromStdString(Current.H->Get("chan"));
    Current.Previous.mdcv_primaries = QString::fromStdString(Current.H->Get("display_primaries"));
    Current.Previous.mdcv_luminance = QString::fromStdString(Current.H->Get("luminance"));
    Current.Previous.clli_maxcll = QString::fromStdString(Current.H->Get("maximum_content_light_level"));
    Current.Previous.clli_maxfall = QString::fromStdString(Current.H->Get("maximum_frame_average_light_level"));

    bool Valid = false;

    if (Current.Valid)
    {
        if (CheckFileName && idregistry.empty() && idvalue.empty())
        {
            idregistry = "ad-id.org";

            //Trying from file name
            QString BaseName = QFileInfo(FileName).baseName();
            int Pos = 0;
            if (AdIdValidator().validate(BaseName, Pos) == QValidator::Acceptable)
            {
                Valid = true;
                idvalue = BaseName.toUtf8().constData();
            }
        }
        else
        {
            QString Value = QString::fromUtf8(idvalue.c_str());
            QValidator::State State = QValidator::Invalid;
            int Pos = 0;
            if (idregistry == "ad-id.org")
                State = AdIdValidator().validate(Value, Pos);
            else if (idregistry.empty())
                State = NoneValidator().validate(Value, Pos);
            else
                State = OtherValidator().validate(Value, Pos);

            if (State == QValidator::Acceptable)
                Valid = true;
        }
    }

    Current.MetaData.AdIDRegistry = QString::fromStdString(idregistry);
    Current.MetaData.AdIDValue = QString::fromStdString(idvalue);
    Current.MetaData.AdIDValid = Valid;
    Current.MetaData.clef = Current.Previous.clef;
    Current.MetaData.prof = Current.Previous.prof;
    Current.MetaData.enof = Current.Previous.enof;
    Current.MetaData.pasp = Current.Previous.pasp;
    Current.MetaData.wscl = Current.Previous.wscl;
    Current.MetaData.fiel = Current.Previous.fiel;
    Current.MetaData.colr = Current.Previous.colr;
    Current.MetaData.gama = Current.Previous.gama;
    Current.MetaData.clap = Current.Previous.clap;
    Current.MetaData.chan = Current.Previous.chan;
    Current.MetaData.mdcv_primaries = Current.Previous.mdcv_primaries;
    Current.MetaData.mdcv_luminance = Current.Previous.mdcv_luminance;
    Current.MetaData.clli_maxcll = Current.Previous.clli_maxcll;
    Current.MetaData.clli_maxfall = Current.Previous.clli_maxfall;

    return Current;
}

//---------------------------------------------------------------------------
void Core::Add_File(const QString &FileName)
{
    //Keeping the modifications not yet saved
    FileList::iterator It = Files.find(FileName);
    if (It != Files.end() && It->Modified())
        return;

    //Adding file to the list
    Files.insert(FileName, Read_Data(FileName, true));
}

//---------------------------------------------------------------------------
size_t Core::Open_Files(const QString &FileName)
{
    if(!QFileInfo(FileName).exists())
        return 0;

    QStringList List;
    if(QFileInfo(FileName).isFile())
        List.push_back(FileName);
    else
    {
        QDirIterator It(FileName, QDir::Files, QDirIterator::Subdirectories);
        while(It.hasNext())
            List.push_back(It.next());
    }

    for(int Pos = 0; Pos < List.size(); Pos++)
        Add_File(List[Pos]);

    return List.size();
}

//---------------------------------------------------------------------------
MetaDataType* Core::Get_MetaData(const QString& FileName)
{
    if(Files.contains(FileName))
        return &Files[FileName].MetaData;

    return NULL;
}

//---------------------------------------------------------------------------
bool Core::Save_File(const QString& FileName)
{
    FileList::iterator It = Files.find(FileName);
    if (It == Files.end())
        return false;

    mp4_Handler* H = It->H.data();
    const MetaDataType& Old = It->Previous;
    const MetaDataType& New = It->MetaData;

    //The file may have been modified since it was read, e.g. it is in the list with another name
    H->Open(FileName_ToZtring(FileName));
    if (!H->PerFile_Error.str().empty())
        return false;

    //Modified fields
    bool Ok = true;
    auto Update = [&](const char* Field, const QString& OldValue, const QString& NewValue)
    {
        if (NewValue != OldValue)
            Ok &= NewValue.isEmpty() ? H->Remove(Field) : H->Set(Field, NewValue.toStdString());
    };

    if (New.AdIDValid && (New.AdIDRegistry != Old.AdIDRegistry || New.AdIDValue != Old.AdIDValue))
    {
        if (New.AdIDRegistry.isEmpty())
        {
            Ok &= H->Remove("com.universaladid.idregistry");
            Ok &= H->Remove("com.universaladid.idvalue");
        }
        else
        {
            Ok &= H->Set("com.universaladid.idregistry", New.AdIDRegistry.toStdString());
            Ok &= H->Set("com.universaladid.idvalue", New.AdIDValue.toStdString());
        }
    }
    Update("clef", Old.clef, New.clef);
    Update("prof", Old.prof, New.prof);
    Update("enof", Old.enof, New.enof);
    Update("pasp", Old.pasp, New.pasp);
    if (New.wscl != Old.wscl) // Can not be removed
        Ok &= H->Set("wscale", New.wscl.toStdString());
    Update("fiel", Old.fiel, New.fiel);
    Update("colr", Old.colr, New.colr);
    Update("gama", Old.gama, New.gama);
    Update("clap", Old.clap, New.clap);
    Update("chan", Old.chan, New.chan);
    if (New.mdcv_primaries != Old.mdcv_primaries || (New.mdcv_primaries.isEmpty() && New.mdcv_luminance != Old.mdcv_luminance)) // Primaries are needed for the luminance
    {
        if (New.mdcv_primaries.isEmpty() && New.mdcv_luminance.isEmpty())
            Ok &= H->Remove("mdcv");
        else if (New.mdcv_primaries.isEmpty())
            Ok &= H->Set("display_primaries", "0,0,0,0,0,0,0,0");
        else
            Ok &= H->Set("display_primaries", New.mdcv_primaries.toStdString());
    }
    if (New.mdcv_luminance != Old.mdcv_luminance)
    {
        if (New.mdcv_primaries.isEmpty() && New.mdcv_luminance.isEmpty())
            Ok &= H->Remove("mdcv");
        else if (New.mdcv_luminance.isEmpty())
            Ok &= H->Set("luminance", "0,0");
        else
            Ok &= H->Set("luminance", New.mdcv_luminance.toStdString());
    }
    if (New.clli_maxcll != Old.clli_maxcll)
    {
        if (New.clli_maxcll.isEmpty() && New.clli_maxfall.isEmpty())
            Ok &= H->Remove("clli");
        else if (New.clli_maxcll.isEmpty())
            Ok &= H->Set("maximum_content_light_level", "0");
        else
            Ok &= H->Set("maximum_content_light_level", New.clli_maxcll.toStdString());
    }
    if (New.clli_maxfall != Old.clli_maxfall)
    {
        if (New.clli_maxfall.isEmpty() && New.clli_maxcll.isEmpty())
            Ok &= H->Remove("clli");
        else if (New.clli_maxfall.isEmpty())
            Ok &= H->Set("maximum_frame_average_light_level", "0");
        else
            Ok &= H->Set("maximum_frame_average_light_level", New.clli_maxfall.toStdString());
    }
    if (!Ok)
        return false;

    //The modifications are kept if there is an error
    H->Save();
    if (!H->PerFile_Error.str().empty())
        return false;

    *It = Read_Data(FileName, false);

    return true;
}
