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
void mp4_moov_trak_mdia_minf_gmhd_tmcd_tcmi::Read_Internal ()
{
    //The content of an existing track is not used, it is kept as it is
    Read_Internal_ReadAllInBuffer();
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_tmcd_tcmi::Modify_Internal()
{
    if (Chunk.Content.IsModified)
        return;

    if (Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi.find(Chunk.trak_Index)==Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi.end())
    {
        Chunk.Content.IsRemovable=true;
        return;
    }

    int64u FontNameSize=Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->FontName.size();
    if (FontNameSize>0xFF)
        throw exception_write("moov trak mdia minf gmhd tmcd tcmi font name too long");

    if (Chunk.Content.Buffer)
        delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset=0;
    Chunk.Content.Size=25+FontNameSize;
    Chunk.Content.Buffer=new int8u[Chunk.Content.Size];

    Put_B1(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->Version);
    Put_B3(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->Flags);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextFont);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextFace);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextSize);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->Reserved);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextColorRed);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextColorGreen);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->TextColorBlue);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->BackgroundColorRed);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->BackgroundColorGreen);
    Put_B2(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->BackgroundColorBlue);
    Put_B1((int8u)FontNameSize);

    for (size_t Pos=0; Pos<Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->FontName.size(); ++Pos)
        Put_B1(Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[Chunk.trak_Index]->FontName[Pos]);

    Chunk.Content.IsModified=true;
    Chunk.Content.Size_IsModified=true;
}

//---------------------------------------------------------------------------
void mp4_moov_trak_mdia_minf_gmhd_tmcd_tcmi::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
