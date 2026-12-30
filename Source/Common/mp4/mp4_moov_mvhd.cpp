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
void mp4_moov_mvhd::Read_Internal ()
{
    Read_Internal_ReadAllInBuffer();

    // Only the last field is used
    if (Chunk.Content.Size!=100 && Chunk.Content.Size!=112) // Version 0 or 1
        return;
    Chunk.Content.Buffer_Offset=(size_t)Chunk.Content.Size-4;
    Get_B4(Global->moov_mvhd_NextTrackID);
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_mvhd::Modify_Internal ()
{
    if (Chunk.Content.Size!=100 && Chunk.Content.Size!=112)
        return;

    Chunk.Content.Buffer_Offset=(size_t)Chunk.Content.Size-4;
    Put_B4(Global->moov_mvhd_NextTrackID);

    Chunk.Content.IsModified=true;
}

//***************************************************************************
// Write
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_mvhd::Write_Internal ()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
