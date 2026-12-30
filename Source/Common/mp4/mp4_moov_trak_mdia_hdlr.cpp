/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a MIT-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#include "Common/mp4/mp4_.h"
//---------------------------------------------------------------------------

//***************************************************************************
// Read
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_hdlr::Read_Internal ()
{
    //Except the kind of track, the content of an existing track is not used, it is kept as it is
    Read_Internal_ReadAllInBuffer();

    //The media information header is not enough because it may be after the sample description
    if (Chunk.Content.Size<12)
        return;
    switch (CC4(Chunk.Content.Buffer+8))
    {
        case 0x76696465 : // vide
                            Global->moov_trak.back()->IsVideo=true;
                            if (Global->moov_trak_FirstVideoIndex==(size_t)-1)
                                Global->moov_trak_FirstVideoIndex=Global->moov_trak.size()-1;
                            break;
        case 0x736F756E : // soun
                            Global->moov_trak.back()->IsSound=true;
                            break;
        default         : ;
    }
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_hdlr::Modify_Internal()
{
    if (Chunk.Content.IsModified)
        return;

    if (Global->moov_trak_mdia_hdlr.find(Chunk.trak_Index)==Global->moov_trak_mdia_hdlr.end())
    {
        Chunk.Content.IsRemovable=true;
        return;
    }

    int64u NameSize=Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentName.size();

    if (Chunk.Content.Buffer)
        delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset=0;
    Chunk.Content.Size=25+NameSize;
    Chunk.Content.Buffer=new int8u[Chunk.Content.Size];

    Put_B1(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->Version);
    Put_B3(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->Flags);
    Put_B4(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentType);
    Put_B4(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentSubtype);
    Put_B4(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentManufacturer);
    Put_B4(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentFlags);
    Put_B4(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentFlagsMask);
    Put_B1((int8u)NameSize);

    for (size_t Pos=0; Pos<Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentName.size(); ++Pos)
        Put_B1(Global->moov_trak_mdia_hdlr[Chunk.trak_Index]->ComponentName[Pos]);

    Chunk.Content.IsModified=true;
    Chunk.Content.Size_IsModified=true;
}

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_hdlr::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}