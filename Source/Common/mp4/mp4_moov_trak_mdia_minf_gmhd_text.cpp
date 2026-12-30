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
void mp4_moov_trak_mdia_minf_gmhd_text::Read_Internal ()
{
    //The content of an existing track is not used, it is kept as it is
    Read_Internal_ReadAllInBuffer();
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_text::Modify_Internal()
{
    if (Chunk.Content.IsModified)
        return;

    if (Global->moov_trak_mdia_minf_gmhd_text.find(Chunk.trak_Index)==Global->moov_trak_mdia_minf_gmhd_text.end() ||
        Global->moov_trak_mdia_minf_gmhd_text[Chunk.trak_Index]->Text.empty())
    {
        Chunk.Content.IsRemovable=true;
        return;
    }

    int64u TextSize=Global->moov_trak_mdia_minf_gmhd_text[Chunk.trak_Index]->Text.size();

    if (Chunk.Content.Buffer)
        delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset=0;
    Chunk.Content.Size=TextSize;
    Chunk.Content.Buffer=new int8u[Chunk.Content.Size];

    for (size_t Pos=0; Pos<TextSize; ++Pos)
        Put_B1(Global->moov_trak_mdia_minf_gmhd_text[Chunk.trak_Index]->Text[Pos]);

    Chunk.Content.IsModified=true;
    Chunk.Content.Size_IsModified=true;
}

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_text::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
