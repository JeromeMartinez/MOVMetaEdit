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
void mp4_moov_meta_ilst::Read_Internal ()
{
    //Integrity
    if (Global->moov_meta_ilst)
        throw exception_read_block("2 moov meta ilst blocks");
    if (!Global->moov_meta_keys)
        throw exception_read_block("moov meta ilst is expected after moov meta keys");
    Global->moov_meta_ilst=new mp4_Base::global::block_moov_meta_ilst;

    //Reading
    Read_Internal_ReadAllInBuffer();

    //Parsing
    while (Chunk.Content.Buffer_Offset < Chunk.Content.Size)
    {
        int32u Key_size, Key_Pos;
        Get_B4(Key_size);
        Get_B4(Key_Pos);
        if (!Key_Pos || Key_Pos>Global->moov_meta_keys->Keys.size())
            throw exception_read_block("moov meta ilst atom name invalid");
        if (Key_size<8 || Key_size-8>Chunk.Content.Size-Chunk.Content.Buffer_Offset)
            throw exception_read_block("moov meta ilst atom size invalid");
        size_t Begin=Chunk.Content.Buffer_Offset;
        size_t End=Begin+Key_size-8;
        global::block_moov_meta_list Item(Key_Pos, string((const char*)Chunk.Content.Buffer+Begin, Key_size-8));

        //Only the first value of Ad-ID is read, the rest is kept as it is
        const global::block_moov_meta_key &Key=Global->moov_meta_keys->Keys[Key_Pos-1];
        if (Key.Is("com.universaladid.idregistry") || Key.Is("com.universaladid.idvalue"))
            while (Chunk.Content.Buffer_Offset<End && !Item.data_Size)
            {
                size_t Pos=Chunk.Content.Buffer_Offset;
                int32u size, name;
                Get_B4(size);
                Get_B4(name);
                if (size<8 || size>End-Pos)
                    throw exception_read_block("moov meta ilst atom size invalid");
                if (name==0x64617461) //data
                {
                    if (size<16)
                        throw exception_read_block("moov meta ilst data atom size invalid");
                    int32u format, locale;
                    Get_B4(format);
                    if (format!=1)
                        throw exception_read_block("universaladid format out of specs");
                    Get_B4(locale);
                    if (locale)
                        throw exception_read_block("universaladid locale out of specs");
                    Item.data_Pos=Pos-Begin;
                    Item.data_Size=size;
                }
                Chunk.Content.Buffer_Offset=Pos+size;
            }

        Chunk.Content.Buffer_Offset=End;
        Global->moov_meta_ilst->Items.push_back(Item);
    }
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_meta_ilst::Modify_Internal()
{
    if (!Global->moov_meta_ilst)
    {
        Chunk.Content.IsRemovable = true;
        return;
    }

    //Creating buffer
    delete[] Chunk.Content.Buffer;
    Chunk.Content.Buffer_Offset = 0;
    Chunk.Content.Size = 0;
    for (const auto& Item : Global->moov_meta_ilst->Items)
        Chunk.Content.Size += 8 + Item.value.size();
    Chunk.Content.Buffer = new int8u[Chunk.Content.Size];

    for (const auto& Item : Global->moov_meta_ilst->Items)
    {
        Put_B4((int32u)(8 + Item.value.size()));
        Put_B4(Item.name);
        Put_String(Item.value.size(), Item.value);
    }

    Chunk.Content.IsModified = true;
    Chunk.Content.Size_IsModified = true;
}

//***************************************************************************
// Write
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_moov_meta_ilst::Write_Internal()
{
    mp4_Base::Write_Internal(Chunk.Content.Buffer, (size_t)Chunk.Content.Size);
}
