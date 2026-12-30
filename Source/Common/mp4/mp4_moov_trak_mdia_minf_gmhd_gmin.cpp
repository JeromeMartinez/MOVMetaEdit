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
void mp4_moov_trak_mdia_minf_gmhd_gmin::Read_Internal ()
{
    //The content of an existing track is not used, it is kept as it is
    Read_Internal_ReadAllInBuffer();
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_gmin::Modify_Internal()
{
    if (Chunk.Content.IsModified)
        return;

    if (Global->moov_trak_mdia_minf_gmhd_gmin.find(Chunk.trak_Index)==Global->moov_trak_mdia_minf_gmhd_gmin.end())
    {
        Chunk.Content.IsRemovable=true;
        return;
    }

    if (Chunk.Content.Buffer)
        delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset=0;
    Chunk.Content.Size=16;
    Chunk.Content.Buffer=new int8u[Chunk.Content.Size];

    Put_B1(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->Version);
    Put_B3(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->Flags);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->GraphicsMode);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->OpColorRed);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->OpColorGreen);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->OpColorBlue);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->Balance);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_gmin[Chunk.trak_Index]->Reserved);

    Chunk.Content.IsModified=true;
    Chunk.Content.Size_IsModified=true;
}

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_gmin::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
