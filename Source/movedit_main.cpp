/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <langinfo.h>
#endif

#include "movedit_structure.h"

#include <locale.h>
#include <math.h>
#include <string.h>
#include <algorithm>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include "ZenLib/Dir.h"
#include "ZenLib/File.h"
using namespace std;
using namespace ZenLib;

static bool WriteAt(File &F, uint64_t Offset, const uint8_t* Buffer, size_t Buffer_Size)
{
    return F.GoTo(Offset)
        && F.Write(Buffer, Buffer_Size) == Buffer_Size
        && F.GoTo(Offset); // Data may be buffered, write errors (e.g. disk full) are visible only after a flush
}

// A file may have several video tracks, it is listed only once
static void AddFile(ZtringList &List, const Ztring &Name)
{
    if (List.empty() || List.back() != Name)
        List.push_back(Name);
}

// Insert a pasp atom, S.pasp_Insert_IsPossible() must be true
static bool pasp_Insert(File &F, const Structure &S, const Structure::track_struct::video_struct &Video, uint32_t h, uint32_t v)
{
    uint8_t Buffer[Structure::pasp_Size];

    // New content: pasp then the moved content
    size_t ToMove_Size = (size_t)S.pasp_Insert_MoveSize(Video);
    vector<uint8_t> Content(Structure::pasp_Size + ToMove_Size);
    int32u2BigEndian(&Content[0], Structure::pasp_Size);
    int32u2BigEndian(&Content[4], Element::pasp);
    int32u2BigEndian(&Content[8], h);
    int32u2BigEndian(&Content[12], v);
    if (ToMove_Size)
    {
        if (!F.GoTo(Video.pasp.Offset) || F.Read(&Content[Structure::pasp_Size], ToMove_Size) != ToMove_Size)
            return false;
    }

    // Extend the file before any other modification, so the file is not corrupted if the disk is full
    if (!S.pasp_Insert_UsesFree() && !WriteAt(F, S.FileSize, &Content[ToMove_Size], Structure::pasp_Size))
    {
        F.Truncate(S.FileSize);
        return false;
    }

    // Free, if there is something remaining
    if (S.pasp_Insert_UsesFree() && S.freeTotalSize > Structure::pasp_Size)
    {
        int32u2BigEndian(Buffer + 0, (uint32_t)(S.freeTotalSize - Structure::pasp_Size));
        int32u2BigEndian(Buffer + 4, Element::free);
        if (!WriteAt(F, S.freeOffset + Structure::pasp_Size, Buffer, 8))
            return false;
    }

    // pasp and moved content
    if (!WriteAt(F, Video.pasp.Offset, &Content[0], Content.size()))
        return false;

    // Size of the atoms containing pasp
    for (size_t i = 0; i < Video.UpOffsets.size(); i++)
    {
        uint64_t TotalSize_New = Video.UpTotalSizes[i] + Structure::pasp_Size;
        if (Video.UpHeaderSizes[i] == 16)
        {
            int64u2BigEndian(Buffer, TotalSize_New);
            if (!WriteAt(F, Video.UpOffsets[i] + 8, Buffer, 8))
                return false;
        }
        else
        {
            int32u2BigEndian(Buffer, (uint32_t)TotalSize_New);
            if (!WriteAt(F, Video.UpOffsets[i], Buffer, 4))
                return false;
        }
    }

    return true;
}

// Path from the command line
static Ztring Path_Get(const char* Arg)
{
#ifdef _WIN32
    // Arg has only the characters of the local code page
    int Count;
    LPWSTR* Args = CommandLineToArgvW(GetCommandLineW(), &Count);
    if (Args)
    {
        Ztring Path;
        if (Count > 1)
            Path.From_Unicode(Args[1]);
        LocalFree(Args);
        return Path;
    }
#endif
    return Ztring(Arg);
}

int main(int argc, char* argv[])
{
#ifndef _WIN32
    // Needed for non-ASCII file names, they are always UTF-8 for ZenLib
    setlocale(LC_CTYPE, "");
    if (strcmp(nl_langinfo(CODESET), "UTF-8") && !setlocale(LC_CTYPE, "C.UTF-8"))
        setlocale(LC_CTYPE, "en_US.UTF-8");
#endif

    if (argc < 2)
    {
        cout << "Usage: " << argv[0] << " FileName [options]" << endl;
        cout << "Options" << endl;
        cout << " -p, --par: modify PAR to 9:10 (--> DAR of 4:3)" << endl;
        cout << " -w, --width-scale: modify width scale to 0.9" << endl;
        cout << " -s, --simulate: No modification" << endl;
        cout << endl;
        cout << "if no option, information is displayed, no modification" << endl;
        cout << "limitation: 720x480 or 720x486 or 720x576" << endl;
        cout << endl;
        cout << "return value:" << endl;
        cout << "0: OK" << endl;
        cout << "-1: Warning" << endl;
        cout << "-2: Error" << endl;
        return -1;
    }

    double wscale_New = 0;
    uint16_t par_h_New = 0;
    uint16_t par_v_New = 0;
    bool simulate = false;
    for (int argp = 2; argp < argc; ++argp)
    {
        cout << argv[argp] << endl;

        if (Ztring(argv[argp]) == __T("-p")
         || Ztring(argv[argp]) == __T("-par")
         || Ztring(argv[argp]) == __T("--par"))
        {
            par_h_New = 9;
            par_v_New = 10;
            if (par_h_New == 0)
            {
                cout << "Can not understand PAR value " << argv[argp] << ", it must be a integer:integer value (e.g. '9:10')" << endl;
                return -1;
            }
        }
        else if (Ztring(argv[argp]) == __T("-w")
              || Ztring(argv[argp]) == __T("-width-scale")
              || Ztring(argv[argp]) == __T("--width-scale"))
        {
            //stringstream Scale_Xss;
            //Scale_Xss << argv[2];
            //Scale_Xss >> wscale_New;
            wscale_New = 0.9;
            if (wscale_New == 0)
            {
                cout << "Can not understand width scale value " << argv[argp] << ", it must be a real number" << endl;
                return -1;
            }
        }
        else if (Ztring(argv[argp]) == __T("-s")
              || Ztring(argv[argp]) == __T("--simulate"))
        {
            simulate = true;
        }
        else
        {
            cout << "Unknown option " << endl;
            return -1;
        }
    }
    cout << endl;
    cout << endl;

    Ztring Path = Path_Get(argv[1]);
    ZtringList ListAll = Dir::GetAllFileNames(Path);
    sort(ListAll.begin(), ListAll.end());
    ListAll.erase(unique(ListAll.begin(), ListAll.end()), ListAll.end()); // Same name may be provided several times
    ZtringList ListReadError;
    if (ListAll.empty() && !Dir::Exists(Path))
        ListReadError.push_back(Path);

    ZtringList List; // Name of the file of each item of Rows
    vector<string> Rows; // Summary, displayed at the end because the names of all files are needed
    ZtringList ListNotDetected;
    ZtringList ListNotCorrected;
    ZtringList ListOpenError;
    ZtringList ListSeekError;
    ZtringList ListWritingError;
    for (ZtringList::iterator Item = ListAll.begin(); Item != ListAll.end(); Item++)
    {
        // Each file is parsed just before being modified, it may have just been modified with another name (e.g. a symbolic link)
        File F_Parsed;
        cout << "Parsing " << Item->To_Local() << std::endl;
        if (!F_Parsed.Open(*Item, File::Access_Read))
        {
            cout << " Can not open file " << endl;
            ListReadError.push_back(*Item);
            continue;
        }
        Structure S(&F_Parsed, *Item);
        S.Parse();
        F_Parsed.Close();

        bool HasError = false; // The file is no more modified after an error, its content is not known
        if (S.IsOk)
        {
            for (std::vector<Structure::track_struct>::iterator Track = S.Tracks.begin(); Track != S.Tracks.end(); Track++)
                if (Track->IsVideo)
                    for (std::vector<Structure::track_struct::video_struct>::iterator Video = Track->Videos.begin(); Video != Track->Videos.end(); Video++)
        {
            stringstream Row;

            // Test if must be modified
            char pasp_ToModify = ' ';
            char wscale_ToModify = ' ';
            if (Track->Width == 720 && (Track->Height == 480 || Track->Height == 486 || Track->Height == 576 || Track->Height == 1080))
            {
                if (par_h_New && !(Video->pasp.h == 9 && Video->pasp.v == 10))
                    pasp_ToModify = 'Y';
                if (wscale_New && Track->WidthScale && !(fabs(Track->WidthScale) >= wscale_New*0.999 && fabs(Track->WidthScale) <= wscale_New*1.001))
                    wscale_ToModify = 'Y';

                if (pasp_ToModify == 'Y')
                {
                    if (!Video->pasp.IsPresent && !S.pasp_Insert_IsPossible(*Video))
                    {
                        pasp_ToModify = 'N';
                        AddFile(ListNotCorrected, S.Name);
                    }
                }
            }
            const bool IsToModify = pasp_ToModify == 'Y' || wscale_ToModify == 'Y';

            File F;
            if (IsToModify && !simulate && !HasError)
            {
                File::access_t Access = File::Access_Write;
                if (pasp_ToModify == 'Y' && !Video->pasp.IsPresent)
                    Access = File::Access_Read_Write;
                if (!F.Open(S.Name, Access))
                {
                    HasError = true;
                    AddFile(ListOpenError, S.Name);
                }
            }

            // PAR
            if (pasp_ToModify == 'Y' && HasError)
                pasp_ToModify = 'N';
            if (Video->pasp.IsPresent)
            {
                stringstream Temp;
                Temp << Video->pasp.h << ":" << Video->pasp.v;
                Row << setw(5) << Temp.str();
            }
            else
                Row << "     ";
            Row << "|";
            if (pasp_ToModify == 'Y')
            {
                if (Video->pasp.IsPresent)
                {
                    if (!simulate)
                    {
                        uint8_t Buffer[8];
                        int32u2BigEndian(Buffer, par_h_New);
                        int32u2BigEndian(Buffer + 4, par_v_New);
                        if (!WriteAt(F, Video->pasp.Offset, Buffer, 8))
                        {
                            HasError = true;
                            pasp_ToModify = 'N';
                            AddFile(ListWritingError, S.Name);
                        }
                    }
                }
                else if (simulate || pasp_Insert(F, S, *Video, par_h_New, par_v_New))
                {
                    // Next modifications in the same file depend on this one, also when simulating
                    S.pasp_Insert_Update(*Video, par_h_New, par_v_New);
                }
                else
                {
                    HasError = true;
                    pasp_ToModify = 'N';
                    AddFile(ListWritingError, S.Name);
                }
            }
            Row << pasp_ToModify;
            Row << "|";

            // Width
            if (Track->Width)
            {
                Row << setw(5) << Track->Width;
            }
            else
                Row << "     ";
            Row << "|";

            // w-scale
            if (wscale_ToModify == 'Y' && HasError)
                wscale_ToModify = 'N';
            if (Track->WidthScale)
            {
                Row << setprecision(3) << fixed << setw(7) << Track->WidthScale;
                Row << "|";
                if (wscale_ToModify == 'Y' && !simulate)
                {
                    if (F.GoTo(Track->WidthScalePos))
                    {
                        uint8_t Buffer[4];
                        int32u2BigEndian(Buffer, (uint32_t)float64_int64s((Track->WidthScale < 0 ? -wscale_New : wscale_New) * 0x10000)); // Sign is kept, else the picture is no more mirrored
                        if (!WriteAt(F, Track->WidthScalePos, Buffer, 4))
                        {
                            HasError = true;
                            wscale_ToModify = 'N';
                            AddFile(ListWritingError, S.Name);
                        }
                    }
                    else
                    {
                        HasError = true;
                        wscale_ToModify = 'N';
                        AddFile(ListSeekError, S.Name);
                    }
                }
                Row << wscale_ToModify;
            }
            else
                Row << "       | ";
            Row << "|";

            // OK
            const char* Ok = "Yes";
            if (IsToModify && HasError)
                Ok = "   ";
            else if (pasp_ToModify == 'N')
                Ok = " No";
            else if (IsToModify)
                Ok = "Mod";

            List.push_back(*Item);
            Rows.push_back(string("|") + Ok + "|" + Row.str());
        }

            // No video track
            if (List.empty() || List.back() != *Item)
            {
                List.push_back(*Item);
                Rows.push_back("|Yes|     | |     |       | |");
            }
        }
        else
        {
            AddFile(ListNotDetected, S.Name);
            List.push_back(*Item);
            Rows.push_back("|   |     | |     |       | |");
        }
    }

    // Removing common data in file name
    if (!List.empty())
    {
        size_t Max = List[0].size();
        for (ZtringList::iterator Item = List.begin(); Item != List.end(); Item++)
        {
            size_t Pos = 0;
            while (Pos < Max && Pos < Item->size() && (*Item)[Pos] == List[0][Pos])
                ++Pos;
            Max = Pos;
        }

        // Cut only after a path separator
        while (Max && List[0][Max - 1] != PathSeparator)
            --Max;

        for (ZtringList::iterator Item = List.begin(); Item != List.end(); Item++)
            Item->erase(0, Max);
    }
    size_t Max = 0;
    for (ZtringList::iterator Item = List.begin(); Item != List.end(); Item++)
        if (Max < Item->size())
            Max = Item->size();
    string FileNameFake;
    FileNameFake.resize(Max, __T(' '));

    cout << endl;
    cout << "Summary:" << endl;
    cout << "OK = file is correctly detected and does not need to be modified ('Yes') or is correctly detected and need to be modified ('Mod') or is correctly detected and need to be modified but not supported ('No') or there was a problem with it (empty)" << endl;
    cout << "PAR = PAR atom is not present ('No'), not present but can be (or is) inserted ('Can'), present and can be (or is) modified (value of the old PAR)" << endl;
    cout << "PAR|M = PAR will be modified ('Y') or should be modified but it is not possible due to feature not implemented ('N')" << endl;
    cout << "w-scale = (old) width scale of the picture" << endl;
    cout << "w-scale|M = w-scale will be modified ('Y')" << endl;
    cout << FileNameFake << "| OK|  PAR|M|Width|w-scale|M|" << endl;
    for (size_t i = 0; i < Rows.size(); i++)
        cout << List[i].To_Local() << string(Max - List[i].size(), ' ') << Rows[i] << endl; // Name may have more bytes than characters

    if (!ListReadError.empty())
    {
        cout << endl;
        cout << "Error, unable to open these files for reading:" << endl;
        for (ZtringList::iterator Item = ListReadError.begin(); Item != ListReadError.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListNotDetected.empty())
    {
        cout << endl;
        cout << "Warning, PAR for these files was not corrected (file not well detected):" << endl;
        for (ZtringList::iterator Item = ListNotDetected.begin(); Item != ListNotDetected.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListNotCorrected.empty())
    {
        cout << endl;
        cout << "Warning, PAR for these files was not corrected (feature not implemented):" << endl;
        for (ZtringList::iterator Item = ListNotCorrected.begin(); Item != ListNotCorrected.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListOpenError.empty())
    {
        cout << endl;
        cout << "Error, unable to open these files for writing:" << endl;
        for (ZtringList::iterator Item = ListOpenError.begin(); Item != ListOpenError.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListSeekError.empty())
    {
        cout << endl;
        cout << "Error, unable to seek in these files:" << endl;
        for (ZtringList::iterator Item = ListSeekError.begin(); Item != ListSeekError.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListWritingError.empty())
    {
        cout << endl;
        cout << "Error, write error (files may be corrupted) with these files:" << endl;
        for (ZtringList::iterator Item = ListWritingError.begin(); Item != ListWritingError.end(); Item++)
            cout << Item->To_Local() << endl;
    }

    if (!ListReadError.empty() || !ListOpenError.empty() || !ListSeekError.empty() || !ListWritingError.empty())
        return -2; //Error
    if (!ListNotDetected.empty() || !ListNotCorrected.empty())
        return -1; //Warning
    return 0;
}

