/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include "movedit_structure.h"

#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include "ZenLib/Dir.h"
#include "ZenLib/File.h"
using namespace std;
using namespace ZenLib;

const uint64_t MOVE_SIZE_MAX = 0x10000000;

Structure::Structure(File* F_, const Ztring &Name_)
    :
    F(F_),
    Name(Name_),
    IsOk(true),
    mdatIsPresent(false),
    moovIsPresent(false),
    freeIsPresent(false),
    moovOffsetMax(0),
    mdatOffset(0),
    FileSize(0),
    freeOffset(0),
    freeTotalSize(0),
    Track(NULL),
    Video(NULL)
{
    Root_ = new atom(F, NULL);
}

Structure::~Structure()
{
    delete Root_;
}

void Structure::Parse()
{
    FileSize = F->Size_Get();
    Root_->TotalSize = FileSize;

    for (;;)
    {
        atom* Item = Root_->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        if (Root_->Subs.size() <= 1)
            switch (Item->Code)
            {
                case Element::free:
                case Element::ftyp:
                case Element::mdat:
                case Element::moov:
                case Element::skip:
                case Element::wide:
                    break;
                default:
                    cout << " Can not detect MOV header " << endl;
                    IsOk = false;
                    return;
            }

        switch (Item->Code)
        {
            case Element::free: free(Item); break;
            case Element::mdat: mdat(Item); break;
            case Element::moov: moov(Item); break;
            default:;
        }
    }

    if (!moovIsPresent)
    {
        cout << " Can not find the moov atom" << endl;
        IsOk = false; //At least 1 moov
    }
}

bool Structure::pasp_Insert_UsesFree() const
{
    return mdatOffset >= moovOffsetMax; // mdat must not move
}

uint64_t Structure::pasp_Insert_MoveSize(const track_struct::video_struct &Video) const
{
    return (pasp_Insert_UsesFree() ? freeOffset : FileSize) - Video.pasp.Offset;
}

bool Structure::pasp_Insert_IsPossible(const track_struct::video_struct &Video) const
{
    if (pasp_Insert_UsesFree())
    {
        if (!freeIsPresent)
            return false;

        // Either the free atom is fully used or there must be enough place for the header of the remaining free atom
        if (freeTotalSize != pasp_Size && freeTotalSize < pasp_Size + 8)
            return false;
        if (freeTotalSize - pasp_Size > (uint32_t)-1)
            return false;
    }

    if (pasp_Insert_MoveSize(Video) > MOVE_SIZE_MAX)
        return false;

    for (size_t i = 0; i < Video.UpTotalSizes.size(); i++)
        if (Video.UpHeaderSizes[i] == 8 && Video.UpTotalSizes[i] + pasp_Size > (uint32_t)-1)
            return false;

    return true;
}

void Structure::pasp_Insert_Update(track_struct::video_struct &Video, uint32_t h, uint32_t v)
{
    const uint64_t Offset = Video.pasp.Offset;

    if (pasp_Insert_UsesFree())
    {
        freeTotalSize -= pasp_Size;
        if (!freeTotalSize)
            freeIsPresent = false;
    }
    else
        FileSize += pasp_Size;
    freeOffset += pasp_Size;
    moovOffsetMax += pasp_Size;

    for (tracks::iterator Track2 = Tracks.begin(); Track2 != Tracks.end(); Track2++)
    {
        if (Track2->WidthScalePos != (uint64_t)-1 && Track2->WidthScalePos >= Offset)
            Track2->WidthScalePos += pasp_Size;

        for (track_struct::videos::iterator Video2 = Track2->Videos.begin(); Video2 != Track2->Videos.end(); Video2++)
        {
            for (size_t i = 0; i < Video2->UpOffsets.size(); i++)
            {
                if (Video2->UpOffsets[i] == Video.UpOffsets[i])
                    Video2->UpTotalSizes[i] += pasp_Size; // Atom containing the inserted atom
                else if (Video2->UpOffsets[i] >= Offset)
                    Video2->UpOffsets[i] += pasp_Size;
            }
            if (&*Video2 != &Video && Video2->pasp.Offset >= Offset)
                Video2->pasp.Offset += pasp_Size;
        }
    }

    Video.pasp.IsPresent = true;
    Video.pasp.h = h;
    Video.pasp.v = v;
    Video.pasp.Offset += 8; // Content
}

void Structure::free(atom* Up)
{
    if (Up->StreamOffset == moovOffsetMax && Up->TotalSize >= pasp_Size)
    {
        freeIsPresent = true;
        freeOffset = Up->StreamOffset;
        freeTotalSize = Up->TotalSize;
    }
}

void Structure::mdat(atom* Up)
{
    mdatIsPresent = true;
    mdatOffset = Up->StreamOffset;
}

void Structure::moov(atom* Up)
{
    if (moovIsPresent)
    {
        cout << " 2 moov atoms, not supported" << endl;
        IsOk = false; // 2 moov rejected
    }
    else
        moovIsPresent = true;
    moovOffsetMax = Up->StreamOffset + Up->TotalSize;
    if (moovOffsetMax > FileSize)
    {
        cout << " Incomplete moov atom" << endl;
        IsOk = false;
        return;
    }

    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
            case Element::cmov:
                cout << " Compressed moov atom, not supported" << endl;
                IsOk = false;
                break;
            case Element::trak: moov_trak(Item); break;
            default:;
        }
    }
}

void Structure::moov_trak(atom* Up)
{
    Tracks.resize(Tracks.size() + 1); //Add 1 track
    Track = &Tracks[Tracks.size() - 1];

    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
            case Element::tkhd: moov_trak_tkhd(Item); break;
            case Element::mdia: moov_trak_mdia(Item); break;
            default:;
        }
    }
}

void Structure::moov_trak_tkhd(atom* Up)
{
    if (!Up->DataLoad())
    {
        IsOk = false;
        return;
    }

    if (Up->DataSize < 1)
    {
        cout << " Can not parse moov_tkhd (no version)" << endl;
        IsOk = false;
        return;
    }
    uint8_t Version = BigEndian2int8u(Up->DataContent);
    if (Version>1)
    {
        cout << " Can not parse moov_tkhd (version not supported)" << endl;
        IsOk = false;
        return;
    }
    if ((Version == 0 && Up->DataSize < 0x54)
        || (Version == 1 && Up->DataSize < 0x60))
    {
        cout << " Can not parse moov_tkhd (too small)" << endl;
        IsOk = false;
        return;
    }
    size_t ExtraBytes = Version == 0 ? 0 : 12; // creation_time, modification_time and duration are 64-bit

    uint16_t Width_Temp = BigEndian2int16u(Up->DataContent + ExtraBytes + 0x4C);
    uint16_t Height_Temp = BigEndian2int16u(Up->DataContent + ExtraBytes + 0x50);
    if (Width_Temp && Height_Temp > 20) // Test if it is video
    {
            double WidthScale_BeforeComma = (double)BigEndian2int16u(Up->DataContent + ExtraBytes + 0x28);
            double WidthScale_AfterComma = (double)BigEndian2int16u(Up->DataContent + ExtraBytes + 0x2A);
            Track->Width = Width_Temp;
            Track->Height = Height_Temp;
            Track->WidthScale = WidthScale_BeforeComma + WidthScale_AfterComma / 65536;
            Track->WidthScalePos = Up->StreamOffset + Up->HeaderSize + ExtraBytes + 0x28;

            cout << " Width = " << Track->Width << ", Height = " << Track->Height << ", Width scale = " << setprecision(3) << fixed << setw(7) << Track->WidthScale << endl;
    }
}

void Structure::moov_trak_mdia(atom* Up)
{
    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
        case Element::minf: moov_trak_mdia_minf(Item); break;
        default:;
        }
    }
}

void Structure::moov_trak_mdia_minf(atom* Up)
{
    atom* stbl = NULL;

    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
            case Element::stbl: stbl = Item; break;
            case Element::vmhd: moov_trak_mdia_minf_vmhd(Item); break;
            default:;
        }
    }

    // At the end because vmhd is needed and may be after stbl
    if (stbl)
        moov_trak_mdia_minf_stbl(stbl);
}

void Structure::moov_trak_mdia_minf_stbl(atom* Up)
{
    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
        case Element::stsd: moov_trak_mdia_minf_stbl_stsd(Item); break;
        default:;
        }
    }
}

void Structure::moov_trak_mdia_minf_stbl_stsd(atom* Up)
{
    if (!Track->IsVideo)
        return; //No need

    if (!Up->DataLoad())
    {
        IsOk = false;
        return;
    }

    if (Up->DataSize < 1)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd (no version)" << endl;
        IsOk = false;
        return;
    }
    uint8_t Version = BigEndian2int8u(Up->DataContent);
    if (Version>0)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd (version not supported)" << endl;
        IsOk = false;
        return;
    }
    if (Up->DataSize < 8)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd (too small)" << endl;
        IsOk = false;
        return;
    }
    uint32_t Count = BigEndian2int32u(Up->DataContent + 4);
    Up->DataSize = 8;

    for (uint32_t Pos = 0; Pos < Count; Pos++) // There may be null bytes after the last description
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        moov_trak_mdia_minf_stbl_stsd_xxxxVideo(Item);
    }
}

void Structure::moov_trak_mdia_minf_stbl_stsd_xxxxVideo(atom* Up)
{
    if (!Up->DataLoad())
    {
        IsOk = false;
        return;
    }

    if (Up->DataSize < 1)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd_xxxxVideo (no version)" << endl;
        IsOk = false;
        return;
    }
    uint8_t Version = BigEndian2int8u(Up->DataContent);
    if (Version>0)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd_xxxxVideo (version not supported)" << endl;
        IsOk = false;
        return;
    }
    if (Up->DataSize < 0x4E)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd_xxxxVideo (too small)" << endl;
        IsOk = false;
        return;
    }

    // If the color table ID is null, palettized content has a color table before the other atoms (QuickTime)
    size_t DataSize = 0x4E;
    uint16_t Depth = BigEndian2int16u(Up->DataContent + 0x4A) & 0x1F; // Without the grayscale flag
    uint16_t ColorTableID = BigEndian2int16u(Up->DataContent + 0x4C);
    if ((Depth == 1 || Depth == 2 || Depth == 4 || Depth == 8) && !ColorTableID)
    {
        DataSize += 8;
        if (Up->DataSize >= DataSize)
            DataSize += ((size_t)BigEndian2int16u(Up->DataContent + 0x54) + 1) * 8; // Count of colors is minus 1
        if (Up->DataSize < DataSize)
        {
            cout << " Can not parse moov_trak_mdia_minf_stbl_stsd_xxxxVideo (color table is too small)" << endl;
            IsOk = false;
            return;
        }
    }
    Up->DataSize = DataSize;

    Track->Videos.resize(Track->Videos.size() + 1);
    Video = &Track->Videos[Track->Videos.size() - 1];

    Video->pasp.Offset = Up->StreamOffset + Up->HeaderSize + Up->DataSize;

    for (;;)
    {
        atom* Item = Up->Next();
        if (Item == NULL)
            break;
        if (!Item->IsOk)
        {
            IsOk = false;
            break;
        }

        switch (Item->Code)
        {
        case Element::pasp: moov_trak_mdia_minf_stbl_stsd_xxxx_pasp(Item); break;
        default:;
        }
    }

    //Saving offsets, from moov to moov_trak_mdia_minf_stbl_stsd_xxxxVideo
    for (atom* Item = Up; Item->Up; Item = Item->Up) // Root is excluded
    {
        Video->UpOffsets.insert(Video->UpOffsets.begin(), Item->StreamOffset);
        Video->UpTotalSizes.insert(Video->UpTotalSizes.begin(), Item->TotalSize);
        Video->UpHeaderSizes.insert(Video->UpHeaderSizes.begin(), Item->HeaderSize);
    }
}

void Structure::moov_trak_mdia_minf_stbl_stsd_xxxx_pasp(atom* Up)
{
    if (!Up->DataLoad())
    {
        IsOk = false;
        return;
    }

    if (Up->DataSize != 8)
    {
        cout << " Can not parse moov_trak_mdia_minf_stbl_stsd_xxxx_pasp (wrong size)" << endl;
        IsOk = false; // Can be neither modified nor inserted
        return;
    }

    Video->pasp.Offset = Up->StreamOffset + Up->HeaderSize;
    Video->pasp.IsPresent = true;
    Video->pasp.h = BigEndian2int32u(Up->DataContent + 0);
    Video->pasp.v = BigEndian2int32u(Up->DataContent + 4);
}

void Structure::moov_trak_mdia_minf_vmhd(atom* Up)
{
    if (!Up->DataLoad())
    {
        IsOk = false;
        return;
    }

    if (Up->DataSize < 1)
    {
        cout << " Can not parse moov_trak_mdia_vmhd (no version)" << endl;
        IsOk = false;
        return;
    }
    uint8_t Version = BigEndian2int8u(Up->DataContent);
    if (Version>0)
    {
        cout << " Can not parse moov_trak_mdia_vmhd (version not supported)" << endl;
        IsOk = false;
        return;
    }
    if (Up->DataSize < 4)
    {
        cout << " Can not parse moov_trak_mdia_vmhd (too small)" << endl;
        IsOk = false;
        return;
    }

    Tracks[Tracks.size() - 1].IsVideo = true;
}
