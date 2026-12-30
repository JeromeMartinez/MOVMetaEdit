/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
*
*  Use of this source code is governed by a MIT-style license that can
*  be found in the License.html file in the root of the source tree.
*/

#include "movedit_atomread.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include "ZenLib/Dir.h"
#include "ZenLib/File.h"
using namespace std;
using namespace ZenLib;


namespace Element
{

    const uint32_t cmov = 0x636D6F76;
    const uint32_t free = 0x66726565;
    const uint32_t ftyp = 0x66747970;
    const uint32_t mdat = 0x6D646174;
    const uint32_t mdia = 0x6D646961;
    const uint32_t minf = 0x6D696E66;
    const uint32_t moov = 0x6D6F6F76;
    const uint32_t pasp = 0x70617370;
    const uint32_t skip = 0x736B6970;
    const uint32_t stbl = 0x7374626C;
    const uint32_t stsd = 0x73747364;
    const uint32_t trak = 0x7472616B;
    const uint32_t tkhd = 0x746B6864;
    const uint32_t vmhd = 0x766D6864;
    const uint32_t wide = 0x77696465;
}

class Structure
{
    atom* Root_;
    File* F;

public:
    Structure  (File* F, const Ztring &Name);
    ~Structure ();

    Ztring      Name;
    bool        IsOk;
    bool        mdatIsPresent;
    bool        moovIsPresent;
    bool        freeIsPresent;
    uint64_t    moovOffsetMax;
    uint64_t    mdatOffset;
    uint64_t    FileSize;
    struct track_struct
    {
        struct video_struct
        {
            struct pasp_struct
            {
                bool        IsPresent;
                uint32_t    h;
                uint32_t    v;
                uint64_t    Offset; // Of the content if present, else of the place where the atom can be inserted

                pasp_struct()
                    :
                    IsPresent(false),
                    h(0),
                    v(0),
                    Offset((uint64_t)-1)
                {
                }
            };

            vector<uint64_t> UpOffsets;
            vector<uint64_t> UpTotalSizes;
            vector<uint64_t> UpHeaderSizes;
            pasp_struct pasp;

            video_struct()
            {
            }
        };

        bool        IsVideo;
        uint16_t    Width;
        uint16_t    Height;
        double      WidthScale;
        uint64_t    WidthScalePos;
        typedef std::vector<video_struct> videos;
        videos      Videos;

        track_struct()
            :
            IsVideo(false),
            Width(0),
            Height(0),
            WidthScale(0),
            WidthScalePos((uint64_t)-1)
        {

        }

    };
    typedef std::vector<track_struct> tracks;
    tracks      Tracks;
    uint64_t    freeOffset;
    uint64_t    freeTotalSize;

    //Temporary references
    track_struct* Track;
    track_struct::video_struct* Video;

    void Parse ();

    // Insertion of a pasp atom
    static const uint32_t pasp_Size = 16;
    bool        pasp_Insert_UsesFree() const; // True if the free atom after moov is shrunk, false if all bytes up to the end of the file are moved
    uint64_t    pasp_Insert_MoveSize(const track_struct::video_struct &Video) const; // Count of bytes to move
    bool        pasp_Insert_IsPossible(const track_struct::video_struct &Video) const;
    void        pasp_Insert_Update(track_struct::video_struct &Video, uint32_t h, uint32_t v); // Update offsets and sizes after the insertion

    void free                                                   (atom* Up);
    void mdat                                                   (atom* Up);
    void moov                                                   (atom* Up);
    void moov_trak                                              (atom* Up);
    void moov_trak_tkhd                                         (atom* Up);
    void moov_trak_mdia                                         (atom* Up);
    void moov_trak_mdia_minf                                    (atom* Up);
    void moov_trak_mdia_minf_stbl                               (atom* Up);
    void moov_trak_mdia_minf_stbl_stsd                          (atom* Up);
    void moov_trak_mdia_minf_stbl_stsd_xxxxVideo                (atom* Up);
    void moov_trak_mdia_minf_stbl_stsd_xxxx_pasp                (atom* Up);
    void moov_trak_mdia_minf_vmhd                               (atom* Up);
};
