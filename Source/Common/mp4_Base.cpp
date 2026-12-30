/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a MIT-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#include "Common/mp4_Handler.h"
#include "Common/mp4/mp4_.h"
#include <iostream>
#include <cstring>

#ifdef MACSTORE
#include "Common/Mac_Helpers.h"
#include "ZenLib/Dir.h"
#endif

using namespace std;
using namespace ZenLib;
//---------------------------------------------------------------------------

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
mp4_Base::mp4_Base (global* Global_In, size_t Level_In)
{
    //Global handler
    Global=Global_In;

    //Chunk
    Chunk.Header.Level=Level_In;
}

//---------------------------------------------------------------------------
mp4_Base::~mp4_Base ()
{
    for (size_t Pos=0; Pos<Subs.size(); Pos++)
        delete Subs[Pos]; //Subs[Pos]=NULL;
}

//***************************************************************************
// Read
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_Base::Read (block &Chunk_In)
{
    //Configuring block data
    Chunk.Header.Name=Chunk_In.Header.Name;
    Chunk.Header.Size= Chunk_In.Header.Size;
    Chunk.Content.Size=Chunk_In.Content.Size;
    Chunk.File_In_Position=Global->In.Position_Get()-Chunk.Header.Size;

    //Trace
    if (Chunk.Header.Level)
    {
        //Offset
        if (Global->In.Position_Get()-Chunk.Header.Size<0x10000000)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x1000000)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x100000)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x10000)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x1000)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x100)
            Global->Trace<<'0';
        if (Global->In.Position_Get()-Chunk.Header.Size<0x10)
            Global->Trace<<'0';
        Global->Trace<<Ztring::ToZtring(Global->In.Position_Get()-Chunk.Header.Size, 16).To_Local()<<' ';

        //Size
        int64u Size=Chunk.Content.Size+Chunk.Header.Size-8;
        if (Size<0x10000000)
            Global->Trace<<'0';
        if (Size<0x1000000)
            Global->Trace<<'0';
        if (Size<0x100000)
            Global->Trace<<'0';
        if (Size<0x10000)
            Global->Trace<<'0';
        if (Size<0x1000)
            Global->Trace<<'0';
        if (Size<0x100)
            Global->Trace<<'0';
        if (Size<0x10)
            Global->Trace<<'0';
        Global->Trace<<Ztring::ToZtring(Size, 16).To_Local()<<' ';

        //Chunk name
        for (size_t Pos=1; Pos<Chunk.Header.Level; Pos++)
            Global->Trace<<"     ";
        Global->Trace<<Ztring().From_CC4(Chunk.Header.Name).To_Local();
        
        //Size
        /*
        for (size_t Pos=Chunk.Header.Level; Pos<4; Pos++)
            Global->Trace<<"     ";
        Global->Trace<<"("<<Ztring::ToZtring(Chunk.Header.Size)<<"+"<<Ztring::ToZtring(Chunk.Content.Size);
        if (Chunk.Content.Size%2)
            Global->Trace<<"+1";
        Global->Trace<<" bytes)";
        */
        
        Global->Trace<<endl;
    }

    //Specific to a block
    Read_Internal();

    if (Chunk.Content.IsModified)
        Chunk_In.Content.IsModified=true;
    if (Chunk.Content.Size_IsModified)
        Chunk_In.Content.Size_IsModified=true;

    //Positioning
    Global->In.GoTo(Chunk.File_In_Position+Chunk.Header.Size+Chunk.Content.Size);

    if (Global->In.Position_Get()>=Global->In.Size_Get())
    {
        //We want at least 1 mdat atom
        if (!Global->mdat)
            throw exception_valid("no mdat atom");
        //We want at least 1 moov atom
        if (Global->moov.empty())
            throw exception_valid("no moov atom");
        //We want at least 1 moov atom
        if (Global->moov.size()>1)
            throw exception_valid("too many moov atoms");
        //moov must be after mdat
        //if (Global->moov[0]->File_Offset < Global->mdat->File_Offset_Begin)
        //    throw exception_read_block("Faststart not yet supported");
        if (Global->moov[0]->File_Offset > Global->mdat->File_Offset_Begin && Global->moov[0]->File_Offset < Global->mdat->File_Offset_End)
            throw exception_read_block("moov atom between 2 mdat atoms not yet supported");
        //UniversalAdId fields already present not supported
        /*if (Global->moov_meta_keys)
            for (size_t i=0; i<Global->moov_meta_keys->Keys.size(); i++)
            {
                global::block_moov_meta_key &key = Global->moov_meta_keys->Keys[i];
                if (key.namespace_==0x6D647461)
                {
                    string value((char*)key.value, key.size-8);
                    if (value=="com.universaladid.idregistry"
                     || value=="com.universaladid.idvalue")
                        throw exception_read_block("UniversalAdId fields already present");
                }
            }*/
    }
}

//---------------------------------------------------------------------------
static bool IsNull_UpToTheEnd (File &F)
{
    int8u Temp[32768];
    while (size_t Size=F.Read(Temp, sizeof(Temp)))
        for (size_t Pos=0; Pos<Size; Pos++)
            if (Temp[Pos])
                return false;
    return true;
}

//---------------------------------------------------------------------------
bool mp4_Base::Read_Header (block &NewChunk)
{
    int8u Temp[8];

    //Atom size and name
    if (Global->In.Position_Get() + 8>Chunk.File_In_Position + Chunk.Header.Size + Chunk.Content.Size)
        throw exception_valid("small");
    if (Global->In.Read(Temp, 8)<8)
        throw exception_read();
    NewChunk.Content.Size = BigEndian2int32u(Temp);
    NewChunk.Header.Name = CC4(Temp + 4);
    if (!NewChunk.Content.Size && !NewChunk.Header.Name)
    {
        //Null bytes after the last atom
        int64u Position = Global->In.Position_Get() - 8;
        if (!Chunk.Header.Level && !IsNull_UpToTheEnd(Global->In)) //Offsets of the content after such bytes are unknown
            throw exception_valid("invalid atom size");
        Global->In.GoTo(Position);
        return false;
    }
    if (!NewChunk.Content.Size && !Chunk.Header.Level)
    {
        //Up to the end of the file
        NewChunk.Content.Size = Global->File_Size - (Global->In.Position_Get() - 8);
        if (NewChunk.Content.Size>0xFFFFFFFF)
            throw exception_read_block("atom without size and bigger than 4 GB not supported");
    }
    if (NewChunk.Content.Size == 1)
    {
        //64-bit size
        if (Global->In.Position_Get() + 8>Chunk.File_In_Position + Chunk.Header.Size + Chunk.Content.Size)
            throw exception_valid("small");
        if (Global->In.Read(Temp, 8)<8)
            throw exception_read();
        NewChunk.Content.Size = BigEndian2int64u(Temp);
        NewChunk.Header.Size = 16;
    }
    else
        NewChunk.Header.Size = 8;

    if (NewChunk.Content.Size<NewChunk.Header.Size)
        throw exception_valid("invalid atom size");
    NewChunk.Content.Size -= NewChunk.Header.Size;
    if (NewChunk.Content.Size>Chunk.File_In_Position + Chunk.Header.Size + Chunk.Content.Size - Global->In.Position_Get())
        throw exception_valid("truncated");

    return true;
}

//---------------------------------------------------------------------------
void mp4_Base::Read_Internal_ReadAllInBuffer ()
{
    //Creating buffer
    if (Chunk.Content.Size==0) //Chunk.Content.Size may be set to something else for customizing
        Chunk.Content.Size=Chunk.Content.Size;
    if (Chunk.Content.Size>(size_t)-1)
        throw exception_read_block("non-audio data exceeds available memory");

    delete[] Chunk.Content.Buffer; Chunk.Content.Buffer=NULL;

    try
    {
        Chunk.Content.Buffer=new int8u[(size_t)Chunk.Content.Size];
    }
    catch(...)
    {
        throw exception_read_block("non-audio data exceeds available memory");
    }

    //Reading
    while(Chunk.Content.Buffer_Offset<Chunk.Content.Size)
    {
        size_t BytesRead=Global->In.Read(Chunk.Content.Buffer+Chunk.Content.Buffer_Offset, (size_t)Chunk.Content.Size-Chunk.Content.Buffer_Offset);
        if (BytesRead==0)
            break; //Read is finished
        Global->CS.Enter();
        Global->Progress=(float)Global->In.Position_Get()/Global->In.Size_Get();
        if (Global->Canceling)
        {
            Global->CS.Leave();
            throw exception_canceled();
        }
        Global->CS.Leave();
        //SleeperThread::msleep(20);
        Chunk.Content.Buffer_Offset+=BytesRead;
    }
    if (Chunk.Content.Buffer_Offset<Chunk.Content.Size)
        throw exception_read();
    Chunk.Content.Buffer_Offset=0;
}

//---------------------------------------------------------------------------
void mp4_Base::Read_Internal_AfterSubs ()
{
    //What is not an atom at the end, e.g. null bytes, is kept
    int64u End=Chunk.File_In_Position+Chunk.Header.Size+Chunk.Content.Size;
    if (Global->In.Position_Get()>=End)
        return;
    Chunk.Content.After_Subs_File_Position=Global->In.Position_Get();
    Chunk.Content.After_Subs_Content_Size=End-Chunk.Content.After_Subs_File_Position;

    //Empty atom
    int8u Temp[8];
    if (Chunk.Content.After_Subs_Content_Size==8 && Global->In.Read(Temp, 8)==8 && BigEndian2int32u(Temp)==8)
        Chunk.Content.After_Subs_Name=CC4(Temp+4);
}

//***************************************************************************
// Modify
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_Base::Modify (int32u Chunk_Name_1, int32u Chunk_Name_2, int32u Chunk_Name_3, int32u Chunk_Name_4, int32u Chunk_Name_5, int32u Chunk_Name_6, int32u Chunk_Name_7, int32u Chunk_Name_8, int32u Chunk_Name_9)
{
    if (Chunk_Name_1==0x00000000)
        Modify_Internal();
    else
        Modify_Internal_Subs(Chunk_Name_1, Chunk_Name_2, Chunk_Name_3, Chunk_Name_4, Chunk_Name_5, Chunk_Name_6, Chunk_Name_7, Chunk_Name_8, Chunk_Name_9);
}

//---------------------------------------------------------------------------
void mp4_Base::Modify_Internal_Subs (int32u Chunk_Name_1, int32u Chunk_Name_2, int32u Chunk_Name_3, int32u Chunk_Name_4, int32u Chunk_Name_5, int32u Chunk_Name_6, int32u Chunk_Name_7, int32u Chunk_Name_8, int32u Chunk_Name_9)
{
    //Parsing subs
    bool Sub_IsFound=false;
    size_t Sub_Pos=0;
    for (; Sub_Pos<Subs.size(); Sub_Pos++)
        if (Chunk_Name_1==0xFFFFFFFF || Subs[Sub_Pos]->Chunk.Header.Name==Chunk_Name_1)
            break;
    
    //Handling when sub is not present
    if (Sub_Pos>=Subs.size())
    {
        Sub_Pos=Insert_Internal(Chunk_Name_1);
        if (Sub_Pos>=Subs.size())
        {
            if (Subs.empty() && !Chunk.Content.Before_Subs_Content_Size && !Chunk.Content.After_Subs_Content_Size)
                Chunk.Content.IsRemovable=true;
            return; //Inserting is not supported
        }
        if (Chunk.Content.After_Subs_Name==Chunk_Name_1)
            Chunk.Content.After_Subs_Content_Size=0; //The empty atom is replaced
        Chunk.Content.IsModified=true;
        Chunk.Content.Size_IsModified=true;
    }

    //Modifying
    Subs[Sub_Pos]->Modify(Chunk_Name_2, Chunk_Name_3, Chunk_Name_4, Chunk_Name_5, Chunk_Name_6, Chunk_Name_7, Chunk_Name_8, Chunk_Name_9, 0x00000000);
    if (Subs[Sub_Pos]->Chunk.Content.IsModified)
        Chunk.Content.IsModified=true;
    if (Subs[Sub_Pos]->Chunk.Content.Size_IsModified)
        Chunk.Content.Size_IsModified=true;
    if (Subs[Sub_Pos]->Chunk.Content.IsRemovable)
    {
        Chunk.Content.IsModified=true;
        Chunk.Content.Size_IsModified=true;
        Subs.erase(Subs.begin()+Sub_Pos);
        Sub_Pos--;
        if (Subs.empty() && !Chunk.Content.Before_Subs_Content_Size && !Chunk.Content.After_Subs_Content_Size)
            Chunk.Content.IsRemovable=true;
    }
}

//***************************************************************************
// Write
//***************************************************************************

//---------------------------------------------------------------------------
static bool Write_At (File &F, int64u Offset, const int8u* Buffer, size_t Size)
{
    if (!Size)
        return true;

    //An error may be detected only when the content is flushed, this is done by the last GoTo()
    return F.GoTo(Offset) && F.Write(Buffer, Size)==Size && F.GoTo(Offset+Size);
}

//---------------------------------------------------------------------------
void mp4_Base::Write ()
{
    //Header
    if (Chunk.Header.Level)
    {
        //Calculating block size
        int64u Block_Size=Block_Size_Get();
        if (Block_Size>0xFFFFFFFF || Chunk.Header.Size == 16)
        {
            int8u Header[16];
            int32u2BigEndian(Header, 1);
            int32u2BigEndian(Header + 4, Chunk.Header.Name);
            int64u2BigEndian(Header + 8, Block_Size);
            Write_Internal(Header, 16);
        }
        else
        {
            int8u Header[8];
            int32u2BigEndian(Header, (int32u)Block_Size);
            int32u2BigEndian(Header+4, Chunk.Header.Name);
            Write_Internal(Header, 8);
        }
    }
    else if (!IsModified())
        return; //Nothing to do if the file is not modifed (Level 0)
    else
        Block_Size_Get(); // Trigger free atom size update

    //Testing if block order is valid from user preferences
    if (Chunk.Header.Level==0 && Global->NewChunksAtTheEnd)
    {
        bool DataChunkMustBeMoved;
        do
        {
            //Calculating the size of block up to data block
            int64u File_Begin_Offset_Theory=Subs[0]->Chunk.Header.Size;
            size_t Pos=0;
            for (; Pos<Subs[0]->Subs.size(); Pos++)
            {
                if (Subs[0]->Subs[Pos]->Chunk.Header.Name==Elements::mdat)
                    break;
                File_Begin_Offset_Theory+=Subs[0]->Subs[Pos]->Block_Size_Get();
            }
            if (Pos==Subs[0]->Subs.size())
                throw exception_write("Should never happen, please contact the developper (mdat block not found)");

            /*
            if (File_Begin_Offset_Theory+8>Global->mdat->File_Offset-8 && File_Begin_Offset_Theory!=Global->mdat->File_Offset-8) //if data block must be moved
            {
                //Moving a block at the end
                while (Pos>0)
                {
                    Pos--;
                    switch (Subs[0]->Subs[Pos]->Chunk.Header.Name)
                    {
                        case Elements::moov :
                                                    {
                                                    mp4_Base* Temp=Subs[0]->Subs[Pos];
                                                    Subs[0]->Subs.erase(Subs[0]->Subs.begin()+Pos);
                                                    Subs[0]->Subs.push_back(Temp);
                                                    DataChunkMustBeMoved=true;
                                                    break;
                                                    }
                        default                  :  ;
                                                    DataChunkMustBeMoved=false;
                    }
                    if (DataChunkMustBeMoved)
                        break;
                }
            }
            else
            */
                DataChunkMustBeMoved=false;
        }
        while (DataChunkMustBeMoved);
    }

    //Content
    if (Chunk.Content.IsModified)
    {
        if (!Subs.empty() || Chunk.Content.Before_Subs_Content_Size || Chunk.Content.After_Subs_Content_Size)
        {
            if (Chunk.Content.Before_Subs_Content_Size)
            {
                int64u Content_Size=Chunk.Content.Size;
                Chunk.Content.Size=Chunk.Content.Before_Subs_Content_Size;
                Write_Internal();
                Chunk.Content.Size=Content_Size;
            }

            for (size_t Pos = 0; Pos < Subs.size(); Pos++)
            {
                bool Out_Buffer_WriteAtEnd_Old = Global->Out_Buffer_WriteAtEnd;
                Subs[Pos]->Write();

                // Going after data part
                if (!Out_Buffer_WriteAtEnd_Old && Global->Out_Buffer_WriteAtEnd)
                {
                    while (Pos < Subs.size() && Subs[Pos]->Chunk.File_In_Position+Subs[Pos]->Chunk.Header.Size+Subs[Pos]->Chunk.Content.Size < Global->mdat->File_Offset_End)
                        Pos++;
                }
            }

            if (Chunk.Content.After_Subs_Content_Size)
                Write_Copy(Chunk.Content.After_Subs_File_Position, Chunk.Content.After_Subs_Content_Size);
        }
        else
            Write_Internal();
    }
    else
        Write_Internal();

    if (Chunk.Header.Level==0 && Global->Out_Buffer_File_TryModification)
    {
        bool Mdat_Position_IsValid=false;
        bool Mdat_Position_MustExpand=false;
        int64u Mdat_End_Offset=0;
        int64u Mdat_Position_Offset=0;
        int8u Mdat_Position[4];

        if (Global->mdat)
        {
            Mdat_End_Offset=Global->mdat->File_Offset_End;
            Mdat_Position_Offset=Global->mdat->Position_Offset;
            if (Mdat_Position_Offset!=(int64u)-1
             && Mdat_Position_Offset>=Global->mdat->File_Offset_Begin
             && Mdat_Position_Offset<=Global->mdat->File_Offset_End)
            {
                if (Mdat_Position_Offset==Global->mdat->File_Offset_End)
                    Mdat_Position_MustExpand=true;
                else if (Mdat_Position_Offset+4<=Global->mdat->File_Offset_End)
                    Mdat_Position_IsValid=true;

                if (Mdat_Position_MustExpand || Mdat_Position_IsValid)
                    int32u2BigEndian(Mdat_Position, Global->mdat->Position);
            }
        }

        if (Mdat_Position_MustExpand)
        {
            if (!Global->Out_Buffer_Begin.Data || Global->Out_Buffer_Begin.Size<Global->mdat->File_Offset_Begin)
                throw exception_write("Can not update mdat size, file may be CORRUPTED");

            // mdat content starts after either 8-byte header (32-bit size) or
            // 16-byte header (64-bit size). We patch the corresponding size field.
            bool Is64bitSize=false;
            if (Global->mdat->File_Offset_Begin>=16)
            {
                size_t Size32_Offset=(size_t)(Global->mdat->File_Offset_Begin-16);
                if (Global->Out_Buffer_Begin.Size>=Size32_Offset+4
                 && BigEndian2int32u(Global->Out_Buffer_Begin.Data+Size32_Offset)==1)
                    Is64bitSize=true;
            }

            size_t Size_Offset=(size_t)(Global->mdat->File_Offset_Begin-8);
            if (Is64bitSize)
            {
                if (Global->Out_Buffer_Begin.Size<Size_Offset+8)
                    throw exception_write("Can not update mdat size, file may be CORRUPTED");
                int64u Size=BigEndian2int64u(Global->Out_Buffer_Begin.Data+Size_Offset);
                int64u2BigEndian(Global->Out_Buffer_Begin.Data+Size_Offset, Size+4);
            }
            else
            {
                if (Global->Out_Buffer_Begin.Size<Size_Offset+4)
                    throw exception_write("Can not update mdat size, file may be CORRUPTED");
                int32u Size=BigEndian2int32u(Global->Out_Buffer_Begin.Data+Size_Offset);
                if (Size>0xFFFFFFFF-4)
                    throw exception_write("mdat size exceeds 32-bit atom size limit");
                int32u2BigEndian(Global->Out_Buffer_Begin.Data+Size_Offset, Size+4);
            }

            //The timecode is written just before the content after mdat
            int8u* Buffer_New=new int8u[4+Global->Out_Buffer_End.Size];
            memcpy(Buffer_New, Mdat_Position, 4);
            if (Global->Out_Buffer_End.Size)
                memcpy(Buffer_New+4, Global->Out_Buffer_End.Data, Global->Out_Buffer_End.Size);
            delete[] Global->Out_Buffer_End.Data; Global->Out_Buffer_End.Data=Buffer_New;
            Global->Out_Buffer_End.Size+=4;
            Global->Out_Buffer_End.Size_Maximum=Global->Out_Buffer_End.Size;
        }

        //Testing if all is OK.
        if (Global->mdat)
        {
            //Test if we can write over the file
            Global->Out_Buffer_File_IsModified=true;
            //if (Global->Out_Buffer_End.Data && Global->mdat->File_Offset+Global->mdat->Size+Global->Out_Buffer_End.Size<Global->In.Size_Get())
            //    Global->Out_Buffer_File_IsModified=false;
            if (Global->Out_Buffer_Begin.Size!=Global->mdat->File_Offset_Begin)
                throw exception_write("Should never happen, please contact the developper (mdat atom would be moved)");
        }

        if (Global->Out_Buffer_File_IsModified)
        {
            //Real writing
            Global->In.Close();
            if (!Global->Out.Open(Global->File_Name, File::Access_Read_Write))
                throw exception_write("Can not open input file in read/write mode");

            int64u Old_Size=Global->Out.Size_Get();
            int64u New_Size=Mdat_End_Offset+Global->Out_Buffer_End.Size;
            size_t End_Size=Global->Out_Buffer_End.Size; //Size of the content after mdat overwriting the old one

            //What is after the old end of the file, first because the file is not yet modified if there is no enough space
            if (New_Size>Old_Size)
            {
                End_Size-=(size_t)(New_Size-Old_Size);
                if (!Write_At(Global->Out, Old_Size, Global->Out_Buffer_End.Data+End_Size, Global->Out_Buffer_End.Size-End_Size))
                {
                    Global->Out.Truncate(Old_Size);
                    throw exception_write("Can not write at the end of the file, file is not modified");
                }
            }

            //Begin
            if (!Write_At(Global->Out, 0, Global->Out_Buffer_Begin.Data, Global->Out_Buffer_Begin.Size))
                throw exception_write("Can not write input file, file may be CORRUPTED");

            // Optional mdat in-place overwrite for Position metadata.
            if (Mdat_Position_IsValid && !Write_At(Global->Out, Mdat_Position_Offset, Mdat_Position, 4))
                throw exception_write("Can not write input file, file may be CORRUPTED");

            //End
            if (!Write_At(Global->Out, Mdat_End_Offset, Global->Out_Buffer_End.Data, End_Size))
                throw exception_write("Can not write the file, file may be CORRUPTED");

            //Padding
            if (New_Size<Old_Size)
            {
                if (!Global->Out.Truncate(New_Size) || Global->Out.Size_Get()!=New_Size) //Trying to truncate, and fallback to add a free atom if it is not possible
                {
                    int64u Remaining=Old_Size-New_Size;
                    if (Remaining<8)
                        Remaining=8;
                    if (Remaining>0xFFFFFFFF)
                        throw exception_write("Content to put with free atom is too big, file may be CORRUPTED");
                    vector<int8u> Free((size_t)Remaining);
                    int32u2BigEndian(&Free[0], (int32u)Remaining);
                    int32u2BigEndian(&Free[4], Elements::free);
                    if (!Write_At(Global->Out, New_Size, &Free[0], Free.size()))
                        throw exception_write("Can not write the file, file may be CORRUPTED");
                }
            }

            //Cleanup
            Global->Out.Close();
        }
        else
        {
            throw exception_write("Not yet implemented");

            //Real writing
            #ifdef MACSTORE
            Global->Temp_Name=makeUniqueFileName();
            Global->Temp_Path=makeTemporaryDirectoryForFile(Global->File_Name.To_UTF8().c_str());

            if (!Global->Out.Create(Global->Temp_Path+Global->Temp_Name, false))
            #else
            if (!Global->Out.Create(Global->File_Name+__T(".tmp"), false))
            #endif
                throw exception_write("Can not create temporary file");

            //Begin
            if (Global->Out_Buffer_Begin.Data)
            {
                if (Global->Out.Write(Global->Out_Buffer_Begin.Data, Global->Out_Buffer_Begin.Size)!=Global->Out_Buffer_Begin.Size)
                    throw exception_write("Can not write temporary file");
            }

            //Middle
            bool Out_Buffer_File_TryModification_Temp=Global->Out_Buffer_File_TryModification;
            int64u Chunk_Content_Size_Temp=Chunk.Content.Size;
            Global->Out_Buffer_File_TryModification=false;
            Chunk.File_In_Position=Global->mdat->File_Offset_Begin-Chunk.Header.Size;
            if (!Global->In.GoTo(Chunk.File_In_Position))
                throw exception_write("Can not seek input file");
            Chunk.Content.Size=Global->mdat->File_Offset_End-Global->mdat->File_Offset_Begin-Chunk.Header.Size;
            Write_Internal(); //We use the already made method, with some configuring before and after
            Global->Out_Buffer_File_TryModification=Out_Buffer_File_TryModification_Temp;
            Chunk.Content.Size=Chunk_Content_Size_Temp;

            //End
            if (Global->Out_Buffer_End.Data)
            {
                if (Global->Out.Write(Global->Out_Buffer_End.Data, Global->Out_Buffer_End.Size)!=Global->Out_Buffer_End.Size)
                    throw exception_write("Can not write temporary file");
            }

            //Cleanup
            Global->In.Close();
            Global->Out.Close();

            //Renaming files
            if (!File::Delete(Global->File_Name))
                throw exception_write("Original file can't be deleted");
            #ifdef MACSTORE
            if (!File::Move(Global->Temp_Path+Global->Temp_Name, Global->File_Name))
            #else
            if (!File::Move(Global->File_Name+__T(".tmp"), Global->File_Name))
            #endif
                throw exception_write("Temporary file can't be renamed");
        }
    }
}

//---------------------------------------------------------------------------
void mp4_Base::Read_Internal ()
{
    Read_Internal_ReadAllInBuffer();
}

//---------------------------------------------------------------------------
void mp4_Base::Write_Internal ()
{
    Write_Copy(Chunk.File_In_Position+Chunk.Header.Size, Chunk.Content.Size);
}

//---------------------------------------------------------------------------
void mp4_Base::Write_Copy (int64u File_Position, int64u Size)
{
    Global->In.GoTo(File_Position);

    int8u Temp[32768];
    while (Size)
    {
        size_t BytesRead=Global->In.Read(Temp, Size>sizeof(Temp)?sizeof(Temp):(size_t)Size);
        if (BytesRead==0)
            throw exception_read(); //The file is smaller than expected
        File_Position+=BytesRead;
        Size-=BytesRead;

        Global->CS.Enter();
        Global->Progress=(float)File_Position/Global->File_Size;
        if (Global->Canceling)
        {
            Global->CS.Leave();
            throw exception_canceled();
        }
        Global->CS.Leave();

        Write_Internal(Temp, BytesRead);
    }
}

//---------------------------------------------------------------------------
void mp4_Base::Write_Internal (const int8u* Temp, size_t Temp_Offset)
{
        //Writing
        if (Global->Out_Buffer_File_TryModification)
        {
            if (!Global->Out_Buffer_WriteAtEnd)
            {
                if (Global->Out_Buffer_Begin.Data==NULL)
                {
                    if (Global->mdat==NULL)
                        throw exception_write(); //TODO: change it
                    Global->Out_Buffer_Begin.Size_Maximum=(size_t)Global->mdat->File_Offset_Begin;
                    Global->Out_Buffer_Begin.Data=new int8u[Global->Out_Buffer_Begin.Size_Maximum];
                }

                if (Global->Out_Buffer_Begin.Size+Temp_Offset>Global->Out_Buffer_Begin.Size_Maximum)
                {
                    //Increasing the buffer size
                    Global->Out_Buffer_Begin.Size_Maximum+=Temp_Offset;
                    Global->Out_Buffer_Begin.Size_Maximum*=2;
                    int8u* Buffer_New=new int8u[Global->Out_Buffer_Begin.Size_Maximum];
                    memcpy(Buffer_New, Global->Out_Buffer_Begin.Data, Global->Out_Buffer_Begin.Size);
                    delete[] Global->Out_Buffer_Begin.Data; Global->Out_Buffer_Begin.Data=Buffer_New;
                }

                memcpy(Global->Out_Buffer_Begin.Data+Global->Out_Buffer_Begin.Size, Temp, Temp_Offset);
                Global->Out_Buffer_Begin.Size+=Temp_Offset;
            }
            else
            {
                if (Global->Out_Buffer_End.Data==NULL)
                {
                    if (Global->mdat==NULL)
                        throw exception_write(); //TODO: change it
                    Global->Out_Buffer_End.Size_Maximum=(size_t)(Global->In.Size_Get()-(Global->mdat->File_Offset_End));
                    Global->Out_Buffer_End.Data=new int8u[Global->Out_Buffer_End.Size_Maximum];
                }

                if (Global->Out_Buffer_End.Size+Temp_Offset>Global->Out_Buffer_End.Size_Maximum)
                {
                    //Increasing the buffer size
                    Global->Out_Buffer_End.Size_Maximum+=Temp_Offset;
                    Global->Out_Buffer_End.Size_Maximum*=2;
                    int8u* Buffer_New=new int8u[Global->Out_Buffer_End.Size_Maximum];
                    memcpy(Buffer_New, Global->Out_Buffer_End.Data, Global->Out_Buffer_End.Size);
                    delete[] Global->Out_Buffer_End.Data; Global->Out_Buffer_End.Data=Buffer_New;
                }

                memcpy(Global->Out_Buffer_End.Data+Global->Out_Buffer_End.Size, Temp, Temp_Offset);
                Global->Out_Buffer_End.Size+=Temp_Offset;
            }
        }
        else
        {
            if (!Global->Out.Opened_Get())
            {
                throw exception_write("Not yet implemented");

                #ifdef MACSTORE
                Global->Temp_Name=makeUniqueFileName();
                Global->Temp_Path=makeTemporaryDirectoryForFile(Global->File_Name.To_UTF8().c_str());
                if (!Global->Out.Create(Global->Temp_Path+Global->Temp_Name))
                    throw exception_write(Ztring(Global->Temp_Path+Global->Temp_Name).To_UTF8()+": temporary file can not be created");
                #else
                if (!Global->Out.Create(Global->File_Name+__T(".tmp")))
                    throw exception_write(Global->File_Name.To_UTF8()+": temporary file can not be created");
                #endif
            }
            if (Global->Out.Write(Temp, Temp_Offset)<Temp_Offset)
                throw exception_write();
        }
}

//---------------------------------------------------------------------------
void mp4_Base::Write_Internal_Subs ()
{
    //Parsing subs
    for (size_t Pos=0; Pos<Subs.size(); Pos++)
        Subs[Pos]->Write();
}

//***************************************************************************
// Size
//***************************************************************************

//---------------------------------------------------------------------------
int64u mp4_Base::Block_Size_Get ()
{
    if ((!Chunk.Content.Size_IsModified || Subs.empty()) && !Chunk.Content.Before_Subs_Content_Size && !Chunk.Content.After_Subs_Content_Size)
    {
        if (!Chunk.Header.Size)
            Chunk.Header.Size = ((Chunk.Header.Size + Chunk.Content.Size) <= 0xFFFFFFFF ? 8 : 16);
        return Chunk.Header.Size + Chunk.Content.Size;
    }

    //Parsing subs
    int64u Size=Chunk.Content.Before_Subs_Content_Size;

    for (size_t Pos=0; Pos<Subs.size(); Pos++)
    {

        if (Pos>0 &&
            Subs[Pos-1]->Chunk.Header.Name==Elements::moov &&
            Subs[Pos]->Chunk.File_In_Position<Global->mdat->File_Offset_Begin &&
            Subs[Pos]->Chunk.File_In_Position!=Size)
        {
            //The free atoms after the moov atom are replaced by a single one having the right size
            while (Pos+1<Subs.size() && Subs[Pos]->Chunk.Header.Name==Elements::free)
            {
                delete Subs[Pos];
                Subs.erase(Subs.begin()+Pos);
            }

            int64u Next_Atom_Position=Subs[Pos]->Chunk.File_In_Position;
            if (Size>Next_Atom_Position) // moov atom is too big
                throw exception_write("moov size exceeds free space before mdat atom");
            if (Size<Next_Atom_Position)
            {
                if (Size+8>Next_Atom_Position) // no enough room for free atom
                    throw exception_write("No enough free space before mdat atom");

                mp4_free* Free=new mp4_free(Global);
                Free->Chunk.Content.Size=Next_Atom_Position-Size-8;
                Free->Chunk.Content.Buffer=new int8u[(size_t)Free->Chunk.Content.Size];
                memset(Free->Chunk.Content.Buffer, 0x00, (size_t)Free->Chunk.Content.Size);
                Free->Chunk.Content.IsModified=true;
                Free->Chunk.Content.Size_IsModified=true;
                Subs.insert(Subs.begin()+Pos, Free);
            }
        }

        Size+=Subs[Pos]->Block_Size_Get();
    }

    Size+=Chunk.Content.After_Subs_Content_Size;

    if (!Chunk.Header.Size)
        Chunk.Header.Size = ((Chunk.Header.Size + Chunk.Content.Size) <= 0xFFFFFFFF ? 8 : 16);
    return Chunk.Header.Size+Size;
}

//---------------------------------------------------------------------------
int64u mp4_Base::Block_Size_Get (int32u Element)
{
    size_t Pos=Subs_Pos_Get(Element);
    if (Pos==(size_t)-1)
        return 0;

    return Subs[Pos]->Block_Size_Get();
}

//---------------------------------------------------------------------------
size_t mp4_Base::Subs_Pos_Get (int32u Element)
{
    size_t Subs_Pos=0;
    for (; Subs_Pos<Subs.size(); Subs_Pos++)
        if (Subs[Subs_Pos]->Chunk.Header.Name==Element)
            break;
    if (Subs_Pos<Subs.size())
        return Subs_Pos;
    else
        return (size_t)-1;
}
