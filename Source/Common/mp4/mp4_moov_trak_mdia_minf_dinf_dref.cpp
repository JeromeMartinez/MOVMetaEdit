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
void mp4_moov_trak_mdia_minf_dinf_dref::Read_Internal ()
{
    //The content of an existing track is not used, it is kept as it is
    Read_Internal_ReadAllInBuffer();
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_dinf_dref::Modify_Internal()
{
    if (Chunk.Content.IsModified)
        return;

    if (Global->moov_trak_mdia_minf_dinf_dref.find(Chunk.trak_Index)==Global->moov_trak_mdia_minf_dinf_dref.end())
        return;

    if (Chunk.Content.Buffer)
        delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset=0;
    Chunk.Content.Before_Subs_Content_Size=8;
    Chunk.Content.Size=Chunk.Content.Before_Subs_Content_Size;
    Chunk.Content.Buffer=new int8u[Chunk.Content.Before_Subs_Content_Size];

    Put_B1(Global->moov_trak_mdia_minf_dinf_dref[Chunk.trak_Index]->Version);
    Put_B3(Global->moov_trak_mdia_minf_dinf_dref[Chunk.trak_Index]->Flags);
    Put_B4(Global->moov_trak_mdia_minf_dinf_dref[Chunk.trak_Index]->EntryCount);

    Chunk.Content.IsModified=true;
    Chunk.Content.Size_IsModified=true;
}

//---------------------------------------------------------------------------
size_t mp4_moov_trak_mdia_minf_dinf_dref::Insert_Internal (int32u Chunk_Name_Insert)
{
    mp4_Base* NewChunk;
    switch (Chunk_Name_Insert)
    {
        case Elements::moov_trak_mdia_minf_dinf_dref_url :  NewChunk=new mp4_moov_trak_mdia_minf_dinf_dref_url(Global); break;
        default                                          :  return Subs.size();
    }

    NewChunk->Chunk.trak_Index=Chunk.trak_Index;

    NewChunk->Modify();
    if (!NewChunk->IsRemovable())
    {
        Subs.push_back(NewChunk); //At the end
        return Subs.size()-1;
    }
    else
    {
        delete NewChunk; //NewChunk=NULL;
        return Subs.size();
    }
}

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_dinf_dref::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
