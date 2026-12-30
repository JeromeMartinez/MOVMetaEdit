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
void mp4_moov_meta_keys::Read_Internal ()
{
    //Integrity
    if (Global->moov_meta_keys)
        throw exception_read_block("2 moov meta keys blocks");
    Global->moov_meta_keys=new mp4_Base::global::block_moov_meta_keys;

    //Reading
    Read_Internal_ReadAllInBuffer();

    int32u Entry_count;
    int8u Version;
    Get_B1(Version);
    if (Version)
        throw exception_read_block("moov meta keys version unsupported");
    Get_B3(Global->moov_meta_keys->Flags);
    Get_B4(Entry_count);
    while (Chunk.Content.Buffer_Offset<Chunk.Content.Size)
    {
        int32u Key_size, Key_namespace;
        Get_B4(Key_size);
        Get_B4(Key_namespace);
        if (Key_size<8 || Key_size-8>Chunk.Content.Size-Chunk.Content.Buffer_Offset)
            throw exception_read_block("moov meta keys Key_size invalid");
        string Key_value((const char*)Chunk.Content.Buffer+Chunk.Content.Buffer_Offset, Key_size-8);
        Skip_XX(Key_size-8);
        if (Key_namespace!=0x6D647461 && (Key_value=="com.universaladid.idregistry" || Key_value=="com.universaladid.idvalue")) //mdta
            throw exception_read_block("UniversalAdId fields not mdta unsupported");

        Global->moov_meta_keys->Keys.push_back(global::block_moov_meta_key(Key_namespace, Key_value));
    }

    if (Entry_count!=Global->moov_meta_keys->Keys.size())
        throw exception_read_block("moov meta keys incoherant");
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_meta_keys::Modify_Internal()
{
    if (!Global->moov_meta_keys)
    {
        Chunk.Content.IsRemovable = true;
        return;
    }

    //Creating buffer
    delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset = 0;
    Chunk.Content.Size = 8;
    for (const auto& Key : Global->moov_meta_keys->Keys)
        Chunk.Content.Size += 8 + Key.value.size();
    Chunk.Content.Buffer = new int8u[Chunk.Content.Size];

    Put_B4(Global->moov_meta_keys->Flags); //Version+Flags
    Put_B4((int32u)Global->moov_meta_keys->Keys.size()); //Count
    for (const auto& Key : Global->moov_meta_keys->Keys)
    {
        Put_B4((int32u)(8 + Key.value.size()));
        Put_B4(Key.namespace_);
        Put_String(Key.value.size(), Key.value);
    }

    Chunk.Content.IsModified = true;
    Chunk.Content.Size_IsModified = true;
}

//***************************************************************************
// Write
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_meta_keys::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
