/*  Copyright (c) MediaArea.net SARL. All Rights Reserved.
 *
 *  Use of this source code is governed by a MIT-style license that can
 *  be found in the License.html file in the root of the source tree.
 */

//---------------------------------------------------------------------------
#include "Common/mp4_Handler.h"
#include "Common/mp4/mp4_.h"
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cmath>
#include <set>
#include <unordered_map>
#include <iostream>
#include <algorithm>
#include "ZenLib/File.h"
#include "ZenLib/Dir.h"
#include "ThirdParty/json/json.hpp"

#ifdef MACSTORE
#include "Common/Mac_Helpers.h"
#include "mp4_Handler.h"
#endif

using namespace std;
using namespace ZenLib;
using namespace nlohmann;
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
const string mp4_Handler_EmptyZtring_Const; //Use it when we can't return a reference to a true Ztring, const version
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Position in the file (green, blue, red, white point) of the red, green, blue, white point values
static const size_t mp4_mdcv_Primaries_Order[8]={4, 5, 0, 1, 2, 3, 6, 7};

//---------------------------------------------------------------------------
static const uint16_t mp4_mdhd_Languages_Gap_Begin=95;
static const uint16_t mp4_mdhd_Languages_Gap_End=128;
static const vector<string> mp4_mdhd_Languages=
{
    "en", // English
    "fr", // French
    "de", // German
    "it", // Italian
    "nl", // Dutch
    "sv", // Swedish
    "es", // Spanish
    "da", // Danish
    "pt", // Portuguese
    "no", // Norwegian
    "he", // Hebrew
    "ja", // Japanese
    "ar", // Arabic
    "fi", // Finnish
    "el", // Greek
    "is", // Icelandic
    "mt", // Maltese
    "tr", // Turkish
    "hr", // Croatian
    "zh-tw", // Chinese (Taiwan)
    "ur", // Urdu
    "hi", // Hindi
    "th", // Thai
    "ko", // Korean
    "lt", // Lithuanian
    "pl", // Polish
    "hu", // Hungarian
    "et", // Estonian
    "lv", // Latvian
    "smi", // Sami
    "fo", // Faroese
    "fa", // Persian
    "ru", // Russian
    "zh-cn", // Chinese (China)
    "nl-be", // Flemish
    "ga", // Irish
    "sq", // Albanian
    "ro", // Romanian
    "cs", // Czech
    "sk", // Slovak
    "sl", // Slovenian
    "yi", // Yiddish
    "sr", // Serbian
    "mk", // Macedonian
    "bg", // Bulgarian
    "uk", // Ukrainian
    "be", // Belarusian
    "uz", // Uzbek
    "kk", // Kazakh
    "az", // Azerbaijani
    "hy-az", // Armenian (Azerbaijani)
    "hy", // Armenian
    "ka", // Georgian
    "mo", // Moldavian
    "ky", // Kirghiz
    "tg", // Tajik
    "tk", // Turkmen
    "mn-cn", // Mongolian (China)
    "mn", // Mongolian
    "ps", // Pushto
    "ku", // Kurdish
    "ks", // Kashmiri
    "sd", // Sindhi
    "bo", // Tibetan
    "ne", // Nepali
    "sa", // Sanskrit
    "mr", // Marathi
    "bn", // Bengali
    "as", // Assamese
    "gu", // Gujarati
    "pa", // Panjabi
    "or", // Oriya
    "ml", // Malayalam
    "kn", // Kannada
    "ta", // Tamil
    "te", // Telugu
    "si", // Sinhala
    "my", // Burmese
    "km", // Khmer
    "lo", // Lao
    "vi", // Vietnamese
    "id", // Indonesian
    "tl", // Tagalog
    "ms", // Malay
    "ms-bn", // Malay (Brunei)
    "am", // Amharic
    "86", // Empty
    "om", // Oromo
    "so", // Somali
    "sw", // Swahili
    "rw", // Kinyarwanda
    "rn", // Rundi
    "ny", // Nyanja
    "mg", // Malagasy
    "eo", // Esperanto
    // Gap 95-127
    "cy", // Welsh
    "eu", // Basque
    "ca", // Catalan
    "la", // Latin
    "qu", // Quechua
    "gn", // Guarani
    "ay", // Aymara
    "tt", // Tatar
    "ug", // Uighur
    "dz", // Dzongkha
    "jv", // Javanese
};

//***************************************************************************
// Helpers
//***************************************************************************

//---------------------------------------------------------------------------
int tfsxml_next_named(tfsxml_string* tfsxml_priv, tfsxml_string* result, const char* name)
{

    while (!tfsxml_next(tfsxml_priv, result))
    {
        if (!tfsxml_strcmp_charp(*result, name))
            return 0;
    }

    return -1;
}

//---------------------------------------------------------------------------
int tfsxml_last_named(tfsxml_string* tfsxml_priv, tfsxml_string* result, const char* name)
{
    while (!tfsxml_next_named(tfsxml_priv, result, name))
    {
        tfsxml_string tfsxml_priv_local = *tfsxml_priv, result_local = *result;
        if (tfsxml_next_named(&tfsxml_priv_local, &result_local, name))
            return 0;
    }

    return -1;
}

//---------------------------------------------------------------------------
string mp4_chan_ChannelDescription (uint32_t ChannelLabel)
{
    switch(ChannelLabel)
    {
        case   0 : return "(None)";
        case   1 : return "L";
        case   2 : return "R";
        case   3 : return "C";
        case   4 : return "LFE";
        case   5 : return "Ls";
        case   6 : return "Rs";
        case   7 : return "Lc";
        case   8 : return "Rc";
        case   9 : return "Cs";
        case  10 : return "Lsd";
        case  11 : return "Rsd";
        case  12 : return "Tcs";
        case  13 : return "Vhl";
        case  14 : return "Vhc";
        case  15 : return "Vhr";
        case  16 : return "Trs";
        case  17 : return "Trs2";
        case  18 : return "Trs3";
        case  33 : return "Lrs";
        case  34 : return "Rrs";
        case  35 : return "Lw";
        case  36 : return "Rw";
        case  37 : return "LFE2";
        case  38 : return "Lt";
        case  39 : return "Rt";
        case  40 : return "HearingImpaired";
        case  41 : return "Narration";
        case  42 : return "M";
        case  43 : return "DialogCentricMix";
        case  44 : return "CenterSurroundDirect";
        case  45 : return "Haptic";
        case 200 : return "W";
        case 201 : return "X";
        case 202 : return "Y";
        case 203 : return "Z";
        case 204 : return "M2";
        case 205 : return "S";
        case 206 : return "X2";
        case 207 : return "Y2";
        case 301 : return "HeadphonesLeft";
        case 302 : return "HeadphonesRight";
        case 304 : return "ClickTrack";
        case 305 : return "ForeignLanguage";
        case 400 : return "Discrete";
        default  :
                    if ((ChannelLabel>>16)==1) //0x10000 to 0x1FFFF, numbered Discrete
                        return "Discrete-"+Ztring::ToZtring(ChannelLabel&0xFFFF).To_UTF8();
                    return Ztring::ToZtring(ChannelLabel).To_UTF8();
    }
}

//---------------------------------------------------------------------------
bool mp4_chan_ChannelCodes (string ChannelLabels, vector<uint32_t> &Codes, bool& Ignore, bool& Delete)
{
    Delete=false;
    Ignore=false;
    Codes.clear();

    transform(ChannelLabels.begin(), ChannelLabels.end(), ChannelLabels.begin(), ::tolower);

    if(ChannelLabels.empty())
        return true;

    if (ChannelLabels=="delete")
    {
        Delete=true;
        return true;
    }
    else if (ChannelLabels=="absent" || ChannelLabels=="nodescription")
    {
        Ignore=true;
        return true;
    }

    size_t Start=0, End=0;
    do
    {
        End = ChannelLabels.find('+', Start);
        string Current=ChannelLabels.substr(Start, End!=string::npos?End-Start:string::npos);
        uint32_t Code;

        istringstream iss(Current);
        iss >> Code;
        if (!iss.fail() && iss.eof())
        {
            Codes.push_back(Code);
            continue;
        }

        transform(Current.begin(), Current.end(), Current.begin(), ::tolower);
        if (Current=="(none)")
            Code=0;
        else if (Current=="l")
            Code=1;
        else if (Current=="r")
            Code=2;
        else if (Current=="c")
            Code=3;
        else if (Current=="lfe")
            Code=4;
        else if (Current=="ls")
            Code=5;
        else if (Current=="rs")
            Code=6;
        else if (Current=="lc")
            Code=7;
        else if (Current=="rc")
            Code=8;
        else if (Current=="cs")
            Code=9;
        else if (Current=="lsd")
            Code=10;
        else if (Current=="rsd")
            Code=11;
        else if (Current=="tcs")
            Code=12;
        else if (Current=="vhl")
            Code=13;
        else if (Current=="vhc")
            Code=14;
        else if (Current=="vhr")
            Code=15;
        else if (Current=="trs")
            Code=16;
        else if (Current=="trs2")
            Code=17;
        else if (Current=="trs3")
            Code=18;
        else if (Current=="lrs")
            Code=33;
        else if (Current=="rrs")
            Code=34;
        else if (Current=="lw")
            Code=35;
        else if (Current=="rw")
            Code=36;
        else if (Current=="lfe2")
            Code=37;
        else if (Current=="lt")
            Code=38;
        else if (Current=="rt")
            Code=39;
        else if (Current=="hearingimpaired")
            Code=40;
        else if (Current=="narration")
            Code=41;
        else if (Current=="m")
            Code=42;
        else if (Current=="dialogcentricmix")
            Code=43;
        else if (Current=="centersurrounddirect")
            Code=44;
        else if (Current=="haptic")
            Code=45;
        else if (Current=="w")
            Code=200;
        else if (Current=="x")
            Code=201;
        else if (Current=="y")
            Code=202;
        else if (Current=="z")
            Code=203;
        else if (Current=="m2")
            Code=204;
        else if (Current=="s")
            Code=205;
        else if (Current=="x2")
            Code=206;
        else if (Current=="y2")
            Code=207;
        else if (Current=="headphonesleft")
            Code=301;
        else if (Current=="headphonesright")
            Code=302;
        else if (Current=="clicktrack")
            Code=304;
        else if (Current=="foreignlanguage")
            Code=305;
        else if (Current=="discrete")
            Code=400;
        else if (Current.size()>9 && Current.find("discrete-")==0)
        {
            uint32_t Number=0;
            istringstream iss(Current.substr(9));
            iss >> Number;
            if (iss.fail() || !iss.eof() || Number>0xFFFF)
                return false;

            Code=0x10000+Number;
        }
        else
            return false;

        Codes.push_back(Code);

    } while((Start=ChannelLabels.find_first_not_of('+', End))!=string::npos);

    return true;
}

//---------------------------------------------------------------------------
string mp4_chan_ChannelLayout(uint32_t ChannelLayoutCode)
{
    switch (ChannelLayoutCode)
    {
        case (0<<16) | 0: return "UseChannelDescriptions";
        case (1<<16) | 0: return "UseChannelBitmap";
        case (100<<16) | 1: return "Mono";
        case (101<<16) | 2: return "Stereo";
        case (102<<16) | 2: return "StereoHeadphones";
        case (103<<16) | 2: return "MatrixStereo";
        case (104<<16) | 2: return "MidSide";
        case (105<<16) | 2: return "XY";
        case (106<<16) | 2: return "Binaural";
        case (107<<16) | 4: return "Ambisonic_BFormat";
        case (108<<16) | 4: return "Quadraphonic";
        case (109<<16) | 5: return "Pentagonal";
        case (110<<16) | 6: return "Hexagonal";
        case (111<<16) | 8: return "Octagonal";
        case (112<<16) | 8: return "Cube";
        // MPEG_1.0 is Mono
        // MPEG_2.0 is Stereo
        case (113<<16) | 3: return "MPEG_3.0A";
        case (114<<16) | 3: return "MPEG_3.0B";
        case (115<<16) | 4: return "MPEG_4.0A";
        case (116<<16) | 4: return "MPEG_4.0B";
        case (117<<16) | 5: return "MPEG_5.0A";
        case (118<<16) | 5: return "MPEG_5.0B";
        case (119<<16) | 5: return "MPEG_5.0C";
        case (120<<16) | 5: return "MPEG_5.0D";
        case (121<<16) | 6: return "MPEG_5.1A";
        case (122<<16) | 6: return "MPEG_5.1B";
        case (123<<16) | 6: return "MPEG_5.1C";
        case (124<<16) | 6: return "MPEG_5.1D";
        case (125<<16) | 7: return "MPEG_6.1A";
        case (126<<16) | 8: return "MPEG_7.1A";
        case (127<<16) | 8: return "MPEG_7.1B";
        case (128<<16) | 8: return "MPEG_7.1C";
        case (129<<16) | 8: return "Emagic_7.1";
        case (130<<16) | 8: return "SMPTE_DTV";
        // ITU_1.0 is Mono
        // ITU_2.0 is Stereo
        case (131<<16) | 3: return "ITU_2.1";
        case (132<<16) | 4: return "ITU_2.2";
        // ITU_3.0 is MPEG_3.0A
        // ITU_3.1 is MPEG_4.0A
        // ITU_3.2 is MPEG_5.0A
        // ITU_3.2.1 is MPEG_5.1A
        // ITU 3.4.1 is MPEG_7.1C
        // DVD_0 is Mono
        // DVD_1 is Stereo
        // DVD_2 is ITU_2.1
        // DVD_3 is ITU_2.2
        case (133<<16) | 3: return "DVD_4";
        case (134<<16) | 4: return "DVD_5";
        case (135<<16) | 5: return "DVD_6";
        // DVD_7 is MPEG_3.0A
        // DVD_8 is MPEG_4.0A
        // DVD_9 is MPEG_5.0A
        case (136<<16) | 4: return "DVD_10";
        case (137<<16) | 5: return "DVD_11";
        // DVD_12 is MPEG_5.1A
        // DVD_13 is MPEG_4.0A
        // DVD_14 is MPEG_5.0A
        // DVD_15 is DVD_10
        // DVD_16 is DVD_11
        // DVD_17 is MPEG_5.1A
        case (138<<16) | 5: return "DVD_18";
        // DVD_19 is MPEG_5.0B
        // DVD_20 is MPEG_5.1B
        // AudioUnit_4 is Quadraphonic
        // AudioUnit_5 is Pentagonal
        // AudioUnit_6 is Hexagonal
        // AudioUnit_8 is Octagonal
        // AudioUnit_5.0 is MPEG_5.0B
        case (139<<16) | 6: return "AudioUnit_6.0";
        case (140<<16) | 7: return "AudioUnit_7.0";
        case (148<<16) | 7: return "AudioUnit_7.0Front";
        // AudioUnit_5.1 is MPEG_5.1A
        // AudioUnit_6.1 is MPEG_6.1A
        // AudioUnit_7.1 is MPEG_7.1C
        // AudioUnit_7.1Front is MPEG_7.1A
        // AAC_3.0 is MPEG_3.0B
        // AAC_Quadraphonic is Quadraphonic
        // AAC_4.0 is MPEG_4.0B
        // AAC_5.0 is MPEG_5.0D
        // AAC_5.1 is MPEG_5.1D
        case (141<<16) | 6: return "AAC_6.0";
        case (142<<16) | 7: return "AAC_6.1";
        case (143<<16) | 7: return "AAC_7.0";
        // AAC_7.1 is MPEG_7.1B
        case (144<<16) | 8: return "AAC_Octagonal";
        case (145<<16) | 16: return "TMH_10.2std";
        case (146<<16) | 21: return "TMH_10.2full";
        case (149<<16) | 2: return "AC3_1.0.1";
        case (150<<16) | 3: return "AC3_3.0";
        case (151<<16) | 4: return "AC3_3.1";
        case (152<<16) | 4: return "AC3_3.0.1";
        case (153<<16) | 4: return "AC3_2.1.1";
        case (154<<16) | 5: return "AC3_3.1.1";
        default:
            if ((ChannelLayoutCode & 0xFFFF0000) == (147<<16))
                return "DiscreteInOrder-" + to_string(ChannelLayoutCode & 0xFFFF);
            else if ((ChannelLayoutCode & 0xFFFF0000) == 0xFFFF0000)
                return "Unknown-" + to_string(ChannelLayoutCode & 0xFFFF);
    }

    return to_string(ChannelLayoutCode);
}

//---------------------------------------------------------------------------
bool mp4_chan_ChannelLayoutCode(string ChannelLayoutLabel, uint32_t &Code)
{
    Code=0;

    if(ChannelLayoutLabel.empty())
        return false;

    istringstream iss(ChannelLayoutLabel);
    iss >> Code;
    if (!iss.fail() && iss.eof())
        return true;

    static const unordered_map<std::string, uint32_t> LayoutCodes = {
        {"usechanneldescriptions", (0<<16) | 0},
        {"usechannelbitmap", (1<<16) | 0},
        {"mono", (100<<16) | 1},
        {"stereo", (101<<16) | 2},
        {"stereoheadphones", (102<<16) | 2},
        {"matrixstereo", (103<<16) | 2},
        {"midside", (104<<16) | 2},
        {"xy", (105<<16) | 2},
        {"binaural", (106<<16) | 2},
        {"ambisonic_bformat", (107<<16) | 4},
        {"quadraphonic", (108<<16) | 4},
        {"pentagonal", (109<<16) | 5},
        {"hexagonal", (110<<16) | 6},
        {"octagonal", (111<<16) | 8},
        {"cube", (112<<16) | 8},
        {"mpeg_1.0", (100<<16) | 1}, // Mono
        {"mpeg_2.0", (101<<16) | 2}, // Stereo
        {"mpeg_3.0a", (113<<16) | 3},
        {"mpeg_3.0b", (114<<16) | 3},
        {"mpeg_4.0a", (115<<16) | 4},
        {"mpeg_4.0b", (116<<16) | 4},
        {"mpeg_5.0a", (117<<16) | 5},
        {"mpeg_5.0b", (118<<16) | 5},
        {"mpeg_5.0c", (119<<16) | 5},
        {"mpeg_5.0d", (120<<16) | 5},
        {"mpeg_5.1a", (121<<16) | 6},
        {"mpeg_5.1b", (122<<16) | 6},
        {"mpeg_5.1c", (123<<16) | 6},
        {"mpeg_5.1d", (124<<16) | 6},
        {"mpeg_6.1a", (125<<16) | 7},
        {"mpeg_7.1a", (126<<16) | 8},
        {"mpeg_7.1b", (127<<16) | 8},
        {"mpeg_7.1c", (128<<16) | 8},
        {"emagic_7.1", (129<<16) | 8},
        {"smpte_dtv", (130<<16) | 8},
        {"itu_1.0", (100<<16) | 1}, // Mono
        {"itu_2.0", (101<<16) | 2}, // Stereo
        {"itu_2.1", (131<<16) | 3},
        {"itu_2.2", (132<<16) | 4},
        {"itu_3.0", (113<<16) | 3}, // MPEG_3.0A
        {"itu_3.1", (115<<16) | 4}, // MPEG_4.0A
        {"itu_3.2", (117<<16) | 5}, // MPEG_5.0A
        {"itu_3.2.1", (121<<16) | 6}, // MPEG_5.1A
        {"itu_3.4.1", (128<<16) | 8}, // MPEG_7.1C
        {"dvd_0", (100<<16) | 1}, // Mono
        {"dvd_1", (101<<16) | 2}, // Stereo
        {"dvd_2", (131<<16) | 3}, // ITU_2.1
        {"dvd_3", (132<<16) | 4}, // ITU_2.2
        {"dvd_4", (133<<16) | 3},
        {"dvd_5", (134<<16) | 4},
        {"dvd_6", (135<<16) | 5},
        {"dvd_7", (113<<16) | 3}, // MPEG_3.0A
        {"dvd_8", (115<<16) | 4}, // MPEG_4.0A
        {"dvd_9", (117<<16) | 5}, // MPEG_5.0A
        {"dvd_10", (136<<16) | 4},
        {"dvd_11", (137<<16) | 5},
        {"dvd_12", (121<<16) | 6}, // MPEG_5.1A
        {"dvd_13", (115<<16) | 4}, // MPEG_4.0A
        {"dvd_14", (117<<16) | 5}, // MPEG_5.0A
        {"dvd_15", (136<<16) | 4}, // DVD_10
        {"dvd_16", (137<<16) | 5}, // DVD_11
        {"dvd_17", (121<<16) | 6}, // MPEG_5.1A
        {"dvd_18", (138<<16) | 5},
        {"dvd_19", (118<<16) | 5}, // MPEG_5.0B
        {"dvd_20", (122<<16) | 6}, // MPEG_5.1B
        {"audiounit_4", (108<<16) | 4}, // Quadraphonic
        {"audiounit_5", (109<<16) | 5}, // Pentagonal
        {"audiounit_6", (110<<16) | 6}, // Hexagonal
        {"audiounit_8", (111<<16) | 8}, // Octogonal
        {"audiounit_5.0", (118<<16) | 5}, // MPEG_5.0B
        {"audiounit_6.0", (139<<16) | 6},
        {"audiounit_7.0", (140<<16) | 7},
        {"audiounit_7.0front", (148<<16) | 7},
        {"audiounit_5.1", (121<<16) | 6}, // MPEG_5.1A
        {"audiounit_6.1", (125<<16) | 7}, // MPEG_6.1A
        {"audiounit_7.1", (128<<16) | 8}, // MPEG_7.1C
        {"audiounit_7.1front", (126<<16) | 8}, // MPEG_7.1A
        {"aac_3.0",  (114<<16) | 3}, // MPEG_3.0B
        {"aac_quadraphonic", (108<<16) | 4}, // Quadraphonic
        {"aac_4.0", (116<<16) | 4}, // MPEG_4.0B
        {"aac_5.0", (120<<16) | 5}, // MPEG_5.0D
        {"aac_5.1", (124<<16) | 6}, // MPEG_5.1D
        {"aac_6.0", (141<<16) | 6},
        {"aac_6.1", (142<<16) | 7},
        {"aac_7.0", (143<<16) | 7},
        {"aac_7.1", (127<<16) | 8}, // MPEG_7.1B
        {"aac_octagonal", (144<<16) | 8},
        {"tmh_10.2std", (145<<16) | 16},
        {"tmh_10.2full", (146<<16) | 21},
        {"ac3_1.0.1", (149<<16) | 2},
        {"ac3_3.0", (150<<16) | 3},
        {"ac3_3.1", (151<<16) | 4},
        {"ac3_3.0.1", (152<<16) | 4},
        {"ac3_2.1.1", (153<<16) | 4},
        {"ac3_3.1.1", (154<<16) | 5}
    };

    transform(ChannelLayoutLabel.begin(), ChannelLayoutLabel.end(), ChannelLayoutLabel.begin(), ::tolower);
    auto It=LayoutCodes.find(ChannelLayoutLabel);
    if (It!=LayoutCodes.end())
        Code=It->second;
    else if (ChannelLayoutLabel.size()>16 && ChannelLayoutLabel.find("discreteinorder-")==0)
    {
        uint32_t Number=0;
        istringstream iss(ChannelLayoutLabel.substr(16));
        iss >> Number;
        if (iss.fail() || !iss.eof() || Number>0xFFFF)
            return false;

        Code=(147<<16) | Number;
    }
    else if (ChannelLayoutLabel.size()>8 && ChannelLayoutLabel.find("unknown-")==0)
    {
        uint32_t Number=0;
        istringstream iss(ChannelLayoutLabel.substr(8));
        iss >> Number;
        if (iss.fail() || !iss.eof() || Number>0xFFFF)
            return false;

        Code=0xFFFF0000 | Number;
    }
    else
        return false;

    return true;
}

//---------------------------------------------------------------------------
string mp4_mdhd_LanguageLabel(uint16_t LanguageCode)
{
    if (LanguageCode>=0x400)
    {
        string Temp;
        Temp.append(1, (char)((LanguageCode>>10&0x1F)+0x60));
        Temp.append(1, (char)((LanguageCode>> 5&0x1F)+0x60));
        Temp.append(1, (char)((LanguageCode>> 0&0x1F)+0x60));
        if (Temp.find_first_not_of("abcdefghijklmnopqrstuvwxyz")==string::npos)
            return Temp;
    }
    else if (LanguageCode<mp4_mdhd_Languages_Gap_Begin)
        return mp4_mdhd_Languages[LanguageCode];
    else if (LanguageCode>=mp4_mdhd_Languages_Gap_End)
    {
        size_t Pos=LanguageCode-(mp4_mdhd_Languages_Gap_End-mp4_mdhd_Languages_Gap_Begin);
        if (Pos<mp4_mdhd_Languages.size())
            return mp4_mdhd_Languages[Pos];
    }

    return to_string(LanguageCode);
}

//---------------------------------------------------------------------------
bool mp4_mdhd_LanguageCode(string LanguageLabel, uint16_t &Code, bool &Ignore, bool &Delete)
{
    Delete=false;
    Ignore=false;
    Code=0;

    if(LanguageLabel.empty())
        return false;

    istringstream iss(LanguageLabel);
    iss >> Code;
    if (!iss.fail() && iss.eof())
        return true;

    transform( LanguageLabel.begin(), LanguageLabel.end(), LanguageLabel.begin(), ::tolower);
    vector<string>::const_iterator It=find(mp4_mdhd_Languages.begin(), mp4_mdhd_Languages.end(), LanguageLabel);
    if (It!=mp4_mdhd_Languages.end())
    {
        Code=(uint16_t)(It-mp4_mdhd_Languages.begin());
        if (Code>=mp4_mdhd_Languages_Gap_Begin)
            Code+=mp4_mdhd_Languages_Gap_End-mp4_mdhd_Languages_Gap_Begin;
        return true;
    }

    if (LanguageLabel.size()==3 &&
        LanguageLabel[0] > 0x60 && LanguageLabel[0] < 0x7B &&
        LanguageLabel[1] > 0x60 && LanguageLabel[1] < 0x7B &&
        LanguageLabel[2] > 0x60 && LanguageLabel[2] < 0x7B)
    {
        Code=(LanguageLabel[0]-0x60)<<10;
        Code|=(LanguageLabel[1]-0x60)<<5;
        Code|=(LanguageLabel[2]-0x60)<<0;
        return true;
    }

    return false;
}

//---------------------------------------------------------------------------
bool mp4_Numbers (const string &Field, const string &Value, vector<double> &Numbers)
{
    static const struct
    {
        const char* Field;
        const char* Separators; // One after each number but the last one
        double      Min;
        double      Max;
        bool        IsInteger;
    }
    Formats[]=
    {
        {"clef",                              "x",                 0, 0xFFFFFFFF/65536.0, false}, // 16.16
        {"prof",                              "x",                 0, 0xFFFFFFFF/65536.0, false}, // 16.16
        {"enof",                              "x",                 0, 0xFFFFFFFF/65536.0, false}, // 16.16
        {"stsd_xxxxvideo_version",            "",                  0, 3,                  true},
        {"temporal_quality",                  "",                  0, 0xFFFFFFFF,         true},
        {"fiel",                              ",",                 0, 0xFF,               true},
        {"colr",                              ",,",                0, 0xFFFF,             true},
        {"gama",                              "",                  0, 0xFFFFFFFF/65536.0, false}, // 16.16
        {"pasp",                              ":",                 1, 0xFFFFFFFF,         true},
        {"display_primaries",                 ",,,,,,,",           0, 0xFFFF/50000.0,     false},
        {"luminance",                         ",",                 0, 0xFFFFFFFF/10000.0, false},
        {"maximum_content_light_level",       "",                  0, 0xFFFF,             false},
        {"maximum_frame_average_light_level", "",                  0, 0xFFFF,             false},
        {"clap",                              ":,:,:,:", -2147483648.0, 0xFFFFFFFF,       true},
        {"wscale",                            "",             -32768, 0x7FFFFFFF/65536.0, false}, // 16.16, signed
        {"hdr_data_from_xml_id",              "",                  0, 0xFFFFFFFF,         true},
    };

    Numbers.clear();
    for (const auto& Format : Formats)
    {
        if (Field!=Format.Field)
            continue;

        const char* Pos=Value.c_str();
        for (const char* Separator=Format.Separators; ; Separator++)
        {
            char* End;
            double Number=strtod(Pos, &End);
            if (End==Pos || !(Number>=Format.Min && Number<=Format.Max) || (Format.IsInteger && Number!=floor(Number)))
                return false;
            Numbers.push_back(Number);

            if (Field=="clap" && *Separator==':' && *End!=':')
            {
                Numbers.push_back(1); // Denominators are optional
                Separator++;
            }

            if (!*Separator)
            {
                if (End!=Value.c_str()+Value.size())
                    return false;
                break;
            }

            if (*End!=*Separator)
                return false;
            Pos=End+1;
        }

        if (Field=="clap") // Only the offsets may be negative, and denominators can not be 0
            for (size_t i=0; i<Numbers.size(); i++)
                if (i!=4 && i!=6 && Numbers[i]<i%2)
                    return false;

        return true;
    }

    return false;
}

//---------------------------------------------------------------------------
// Frame numbers skipped at each minute not multiple of 10 with drop frame, 0 if drop frame is not possible with this frame rate
int32u mp4_TimeCode_Dropped (int32u FramesPerSecond)
{
    return FramesPerSecond%30?0:FramesPerSecond/15; // 2 for 29.97 fps, 4 for 59.94 fps
}

//---------------------------------------------------------------------------
// Frame number of a timecode (HH:MM:SS:FF, last separator is ';' or '.' for drop frame), (int64u)-1 if there is no such timecode
// Only the format is checked if the frame rate is not known (0)
int64u mp4_TimeCode_FrameNumber (const string &Value, int32u FramesPerSecond, bool &IsDropFrame)
{
    unsigned int Hours, Minutes, Seconds, Frames;
    char Separator;
    int Size=0;
    if (Value.find_first_not_of("0123456789:;.")!=string::npos
     || sscanf(Value.c_str(), "%2u:%2u:%2u%c%2u%n", &Hours, &Minutes, &Seconds, &Separator, &Frames, &Size)!=5
     || (size_t)Size!=Value.size()
     || (Separator>='0' && Separator<='9')
     || Minutes>=60
     || Seconds>=60)
        return (int64u)-1;

    IsDropFrame=Separator!=':';
    if (!FramesPerSecond)
        return 0;
    if (Frames>=FramesPerSecond)
        return (int64u)-1;

    Minutes+=Hours*60;
    int64u FrameNumber=((int64u)Minutes*60+Seconds)*FramesPerSecond+Frames;
    if (IsDropFrame)
    {
        int32u Dropped=mp4_TimeCode_Dropped(FramesPerSecond);
        if (!Dropped || (Minutes%10 && !Seconds && Frames<Dropped))
            return (int64u)-1;
        FrameNumber-=(int64u)Dropped*(Minutes-Minutes/10);
    }

    return FrameNumber;
}

//---------------------------------------------------------------------------
int64u stts_SamplesFromDuration(const vector<mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts::entry>& SttsEntries, int64u Duration)
{
    int64u RemainingTime=Duration;
    int64u SampleCount=0;
    for (size_t i=0; i<SttsEntries.size(); i++)
    {
        if (!SttsEntries[i].SampleDuration)
            return (int64u)-1;
        int64u EntryDuration=(int64u)SttsEntries[i].SampleCount*SttsEntries[i].SampleDuration;
        if (RemainingTime>=EntryDuration)
        {
            SampleCount+=SttsEntries[i].SampleCount;
            RemainingTime-=EntryDuration;
            continue;
        }
        SampleCount+=RemainingTime/SttsEntries[i].SampleDuration;
        RemainingTime=0;
        break;
    }
    if (RemainingTime && !SttsEntries.empty())
    {
        int64u LastSampleDuration=SttsEntries.back().SampleDuration;
        if (!LastSampleDuration)
            return (int64u)-1;
        SampleCount+=RemainingTime/LastSampleDuration;
    }
    return SampleCount;
}

//---------------------------------------------------------------------------
int64u stts_TotalSampleDuration(const vector<mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts::entry>& SttsEntries)
{
    int64u TotalDuration=0;
    for (size_t i=0; i<SttsEntries.size(); i++)
        TotalDuration+=(int64u)SttsEntries[i].SampleCount*SttsEntries[i].SampleDuration;

    return TotalDuration;
}

//---------------------------------------------------------------------------
// Duration of most of the samples
int32u stts_SampleDuration(const vector<mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts::entry>& SttsEntries)
{
    map<int32u, int64u> SampleCounts;
    int32u SampleDuration=0;
    for (const auto& Entry : SttsEntries)
    {
        SampleCounts[Entry.SampleDuration]+=Entry.SampleCount;
        if (SampleCounts[Entry.SampleDuration]>SampleCounts[SampleDuration])
            SampleDuration=Entry.SampleDuration;
    }

    return SampleDuration;
}

//---------------------------------------------------------------------------
// Nominal frame rate of a timecode track, or of the first video track if it is not known (e.g. new timecode track), 0 if there is none
int32u tmcd_FramesPerSecond(const mp4_Base::global* Global, size_t trak_Index)
{
    auto tmcd=Global->moov_trak_mdia_minf_stbl_stsd_tmcd.find(trak_Index);
    if (tmcd!=Global->moov_trak_mdia_minf_stbl_stsd_tmcd.end() && tmcd->second->NumberOfFrames)
        return tmcd->second->NumberOfFrames;

    auto mdhd=Global->moov_trak_mdia_mdhd.find(Global->moov_trak_FirstVideoIndex);
    auto stts=Global->moov_trak_mdia_minf_stbl_stts.find(Global->moov_trak_FirstVideoIndex);
    if (mdhd==Global->moov_trak_mdia_mdhd.end() || stts==Global->moov_trak_mdia_minf_stbl_stts.end())
        return 0;

    int64u SamplesInTenSeconds=stts_SamplesFromDuration(stts->second->Entries, (int64u)mdhd->second->TimeScale*10);
    if (SamplesInTenSeconds==(int64u)-1)
        return 0;

    return (int32u)((SamplesInTenSeconds+5)/10);
}

//---------------------------------------------------------------------------
// Index of the timecode track referenced by the first video track, (size_t)-1 if there is none
size_t tref_tmcd_trak_Index(const mp4_Base::global* Global)
{
    map<size_t, mp4_Base::global::block_moov_trak_tref_tmcd*>::const_iterator tref=Global->moov_trak_tref_tmcd.find(Global->moov_trak_FirstVideoIndex);
    if (tref==Global->moov_trak_tref_tmcd.end())
        return (size_t)-1;

    for (map<size_t, mp4_Base::global::block_moov_trak_tkhd*>::const_iterator tkhd=Global->moov_trak_tkhd.begin(); tkhd!=Global->moov_trak_tkhd.end(); ++tkhd)
        if (tkhd->second->TrackID==tref->second->TrackID && tkhd->first<Global->moov_trak.size() && Global->moov_trak[tkhd->first]->IsTimeCode)
            return tkhd->first;

    return (size_t)-1;
}

//---------------------------------------------------------------------------
// ID for a new track, the next one of the header of the movie is updated
int32u mvhd_TrackID_New(mp4_Base::global* Global)
{
    set<int32u> TrackIDs;
    for (const auto& tkhd : Global->moov_trak_tkhd)
        TrackIDs.insert(tkhd.second->TrackID);

    // The next ID is bigger than all the IDs in use, the maximum value means that an unused ID must be searched
    const int64u Maximum=(int32u)-1;
    int64u NextTrackID=max((int64u)Global->moov_mvhd_NextTrackID, (TrackIDs.empty()?0:(int64u)*TrackIDs.rbegin())+1);
    int32u TrackID;
    if (NextTrackID<Maximum)
        TrackID=(int32u)NextTrackID++;
    else
        for (TrackID=1; TrackIDs.count(TrackID); TrackID++);
    Global->moov_mvhd_NextTrackID=(int32u)min(NextTrackID, Maximum);

    return TrackID;
}

//***************************************************************************
// Constructor/Destructor
//***************************************************************************

//---------------------------------------------------------------------------
mp4_Handler::mp4_Handler ()
{
    //Configuration
    Overwrite_Reject=false;
    NewChunksAtTheEnd=false;
    HdrDataFromXmlId=(size_t)-1;
    HdrDataFromXmlHasLightLevels=true;

    //Internal
    Chunks=NULL;
    File_IsValid=false;
    File_IsCanceled=false;
}

//---------------------------------------------------------------------------
mp4_Handler::~mp4_Handler ()
{
    delete Chunks; //Chunks=NULL;
}

//***************************************************************************
// I/O
//***************************************************************************

//---------------------------------------------------------------------------
bool mp4_Handler::Open(const string &FileName)
{
    //Init
    PerFile_Error.str(string());
    File_IsValid=false;
    File_IsCanceled=false;
    bool ReturnValue=true;
    
    //Global info
    delete Chunks; Chunks=new mp4();
    Chunks->Global->File_Name.From_Local(FileName);

    //Opening file
    if (!File::Exists(Chunks->Global->File_Name) || !Chunks->Global->In.Open(Chunks->Global->File_Name))
    {
        Errors<<FileName<<": File does not exist"<<endl;
        PerFile_Error<<"File does not exist";
        return false;
    }
    Chunks->Global->File_Size=Chunks->Global->In.Size_Get();
    Chunks->Global->File_Date=Chunks->Global->In.Created_Local_Get();
    if (Chunks->Global->File_Date.empty())
        Chunks->Global->File_Date=Chunks->Global->In.Modified_Local_Get();

    //Base
    mp4_Base::block Chunk;
    Chunk.Header.Size=16;
    Chunk.Content.Size=Chunks->Global->File_Size;
    Options_Update();

    //Parsing
    try
    {
        Chunks->Read(Chunk);
        File_IsValid=true;
    }
    catch (exception_canceled &)
    {
        CriticalSectionLocker(Chunks->Global->CS);
        File_IsCanceled=true;
        Chunks->Global->Canceling=false;
        ReturnValue=false;
    }
    catch (exception_read_block &e)
    {
        Errors<<Chunks->Global->File_Name.To_Local()<<": "<<(Chunk.Header.Name?(Ztring().From_CC4(Chunk.Header.Name).To_Local()+" "):string())<<" "<<e.what()<<endl;
        PerFile_Error<<(Chunk.Header.Name?(Ztring().From_CC4(Chunk.Header.Name).To_Local()+" "):string())<<e.what();
    }
    catch (exception &e)
    {
        Errors<<Chunks->Global->File_Name.To_Local() <<": "<<e.what()<<endl;
        PerFile_Error<<e.what();
        ReturnValue=false;
    }

    //Cleanup
    Chunks->Global->In.Close();

    CriticalSectionLocker(Chunks->Global->CS);
    Chunks->Global->Progress=1;
    
    return ReturnValue;
}

//---------------------------------------------------------------------------
bool mp4_Handler::Save()
{
    //Init
    PerFile_Error.str(string());

    //Integrity
    if (Chunks==NULL)
    {
        Errors<<"(No file name): Internal error"<<endl;
        PerFile_Error << "Internal error";
        return false;
    }

    Chunks->Global->CS.Enter();
    Chunks->Global->Progress=(float)0.05;
    Chunks->Global->CS.Leave();

    //Write only if modified
    if (!IsModified_Get())
    {
        Information<<Chunks->Global->File_Name.To_Local()<<": Nothing to do"<<endl;
        return false;
    }

    //Modifying the blocks in memory
    if (Chunks->Global->moov_meta_hdlr_Modified)
        Chunks->Modify(Elements::moov, Elements::moov_meta, Elements::moov_meta_hdlr);
    if (Chunks->Global->moov_meta_keys_Modified)
        Chunks->Modify(Elements::moov, Elements::moov_meta, Elements::moov_meta_keys);
    if (Chunks->Global->moov_meta_ilst_Modified)
        Chunks->Modify(Elements::moov, Elements::moov_meta, Elements::moov_meta_ilst);


    // Modify/add tmcd timecode track for first video track
    if (Chunks->Global->moov_trak_tkhd.count((size_t)-1)) // New track, see Set()
    {
        size_t trak_Index=Chunks->Global->moov_trak.size();
        int32u TrackID=0;

        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                Chunks->Chunk.Content.IsModified=true;
                Chunks->Chunk.Content.Size_IsModified=true;
                Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;

                // trak
                size_t NewChunkPos=Chunks->Subs[Pos]->Insert_Internal(Elements::moov_trak);
                if (NewChunkPos>=Chunks->Subs[Pos]->Subs.size())
                    break;
                Chunks->Global->moov_trak.back()->IsTimeCode=true;

                // tkhd
                mp4_Base::global::block_moov_trak_tkhd* tkhd=Chunks->Global->moov_trak_tkhd[(size_t)-1];
                Chunks->Global->moov_trak_tkhd.erase((size_t)-1);
                TrackID=mvhd_TrackID_New(Chunks->Global);
                tkhd->TrackID=TrackID;
                Chunks->Global->moov_trak_tkhd[trak_Index]=tkhd;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_tkhd);

                // mvhd
                Chunks->Subs[Pos]->Modify(Elements::moov_mvhd);

                // elst
                mp4_Base::global::block_moov_trak_edts_elst* elst=Chunks->Global->moov_trak_edts_elst[(int64u)-1];
                Chunks->Global->moov_trak_edts_elst.erase((int64u)-1);
                Chunks->Global->moov_trak_edts_elst[trak_Index]=elst;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_edts,
                                                             Elements::moov_trak_edts_elst);

                // mdhd
                mp4_Base::global::block_moov_trak_mdia_mdhd* mdhd=Chunks->Global->moov_trak_mdia_mdhd[(size_t)-1];
                Chunks->Global->moov_trak_mdia_mdhd.erase((size_t)-1);
                Chunks->Global->moov_trak_mdia_mdhd[trak_Index]=mdhd;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_mdhd);

                // hdlr (mdia)
                mp4_Base::global::block_moov_trak_xxxx_hdlr* mdia_hdlr=Chunks->Global->moov_trak_mdia_hdlr[(int64u)-1];
                Chunks->Global->moov_trak_mdia_hdlr.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_hdlr[trak_Index]=mdia_hdlr;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_hdlr);

                // gmin
                mp4_Base::global::block_moov_trak_mdia_minf_gmhd_gmin* gmin=Chunks->Global->moov_trak_mdia_minf_gmhd_gmin[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_gmhd_gmin.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_gmhd_gmin[trak_Index]=gmin;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_gmhd,
                                                             Elements::moov_trak_mdia_minf_gmhd_gmin);

                // text
                mp4_Base::global::block_moov_trak_mdia_minf_gmhd_text* text=Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_gmhd_text.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[trak_Index]=text;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_gmhd,
                                                             Elements::moov_trak_mdia_minf_gmhd_text);

                //hdlr (minf)
                mp4_Base::global::block_moov_trak_xxxx_hdlr* minf_hdlr=Chunks->Global->moov_trak_mdia_minf_hdlr[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_hdlr.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_hdlr[trak_Index]=minf_hdlr;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_hdlr);

                // dref
                mp4_Base::global::block_moov_trak_mdia_minf_dinf_dref* dref=Chunks->Global->moov_trak_mdia_minf_dinf_dref[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_dinf_dref.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_dinf_dref[trak_Index]=dref;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_dinf,
                                                             Elements::moov_trak_mdia_minf_dinf_dref);

                // url
                mp4_Base::global::block_moov_trak_mdia_minf_dinf_dref_url* url=Chunks->Global->moov_trak_mdia_minf_dinf_dref_url[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_dinf_dref_url.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_dinf_dref_url[trak_Index]=url;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_dinf,
                                                             Elements::moov_trak_mdia_minf_dinf_dref,
                                                             Elements::moov_trak_mdia_minf_dinf_dref_url);

                // tcmi
                mp4_Base::global::block_moov_trak_mdia_minf_gmhd_tmcd_tcmi* tcmi=Chunks->Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[trak_Index]=tcmi;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_gmhd,
                                                             Elements::moov_trak_mdia_minf_gmhd_tmcd,
                                                             Elements::moov_trak_mdia_minf_gmhd_tmcd_tcmi);

                // stsd
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd* stsd=Chunks->Global->moov_trak_mdia_minf_stbl_stsd[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd[trak_Index]=stsd;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             Elements::moov_trak_mdia_minf_stbl_stsd);

                // tmcd (sample description)
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_tmcd* stsd_tmcd=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[trak_Index]=stsd_tmcd;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             Elements::moov_trak_mdia_minf_stbl_stsd,
                                                             Elements::moov_trak_mdia_minf_stbl_stsd_tmcd);

                // stts
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts* stts=Chunks->Global->moov_trak_mdia_minf_stbl_stts[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stts.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stts[trak_Index]=stts;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             Elements::moov_trak_mdia_minf_stbl_stts);

                // stsc
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsc* stsc=Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[trak_Index]=stsc;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             Elements::moov_trak_mdia_minf_stbl_stsc);

                // stsz
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsz* stsz=Chunks->Global->moov_trak_mdia_minf_stbl_stsz[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz[trak_Index]=stsz;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             Elements::moov_trak_mdia_minf_stbl_stsz);

                // stco or co64
                mp4_Base::global::block_moov_trak_mdia_minf_stbl_stco* stco=Chunks->Global->moov_trak_mdia_minf_stbl_stco[(int64u)-1];
                Chunks->Global->moov_trak_mdia_minf_stbl_stco.erase((int64u)-1);
                Chunks->Global->moov_trak_mdia_minf_stbl_stco[trak_Index]=stco;

                Chunks->Subs[Pos]->Subs[NewChunkPos]->Modify(Elements::moov_trak_mdia,
                                                             Elements::moov_trak_mdia_minf,
                                                             Elements::moov_trak_mdia_minf_stbl,
                                                             stco->Entries[0]>0xFFFFFFFF?Elements::moov_trak_mdia_minf_stbl_co64:Elements::moov_trak_mdia_minf_stbl_stco);

                break;
            }
        }

        if (trak_Index==Chunks->Global->moov_trak.size())
        {
            //TODO: error
        }
        Chunks->Global->moov_trak_tref_tmcd[Chunks->Global->moov_trak_FirstVideoIndex]->TrackID=TrackID;
    }
    else if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd_Modified)
    {
        size_t trak_Index=0;
        bool Found=false;
        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                size_t TimeCodeTrack_Index=tref_tmcd_trak_Index(Chunks->Global);
                for (size_t Pos2=0; Pos2<Chunks->Subs[Pos]->Subs.size(); Pos2++)
                {
                    if (Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Header.Name==Elements::moov_trak)
                    {
                        if (trak_Index==TimeCodeTrack_Index)
                        {
                            Chunks->Chunk.Content.IsModified=true;
                            Chunks->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia,
                                                                  Elements::moov_trak_mdia_minf,
                                                                  Elements::moov_trak_mdia_minf_stbl,
                                                                  Elements::moov_trak_mdia_minf_stbl_stsd,
                                                                  Elements::moov_trak_mdia_minf_stbl_stsd_tmcd);
                            break;
                        }
                        trak_Index++;
                    }
                }
                break;
            }
        }
    }

    // Modify the Position in the mdat chunk
    if (Chunks->Global->mdat && Chunks->Global->mdat->Position_Offset!=(int64u)-1)
    {
        Chunks->Chunk.Content.IsModified=true;
        Chunks->Chunk.Content.Size_IsModified=true;
    }

    //Modify fist video track
    {
        size_t trak_Index=0;
        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            bool Found=false;
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                for (size_t Pos2=0; Pos2<Chunks->Subs[Pos]->Subs.size(); Pos2++)
                {
                    if (Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Header.Name==Elements::moov_trak)
                    {
                        if (trak_Index<Chunks->Global->moov_trak.size() && Chunks->Global->moov_trak[trak_Index]->IsVideo)
                        {
                            bool Modified=false;

                            if (Chunks->Global->moov_trak_tkhd_Modified)
                            {
                                Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tkhd);
                                Modified=true;
                            }
                            if (Chunks->Global->moov_trak_tapt_clef_Modified)
                            {
                                Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tapt, Elements::moov_trak_tapt_clef);
                                Modified=true;
                            }
                            if (Chunks->Global->moov_trak_tapt_prof_Modified)
                            {
                                Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tapt, Elements::moov_trak_tapt_prof);
                                Modified=true;
                            }
                            if (Chunks->Global->moov_trak_tapt_enof_Modified)
                            {
                                Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tapt, Elements::moov_trak_tapt_enof);
                                Modified=true;
                            }
                            if (Chunks->Global->moov_trak_tref_tmcd_Modified)
                            {
                                Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tref, Elements::moov_trak_tref_tmcd);
                                Modified=true;
                            }
                            if (Chunks->Global->moov_trak[trak_Index]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
                            {
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_clap);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_colr);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_fiel);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_gama);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_pasp);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv_Modified)
                                {                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv);
                                    Modified=true;
                                }
                                if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli_Modified)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf, Elements::moov_trak_mdia_minf_stbl, Elements::moov_trak_mdia_minf_stbl_stsd, Elements::moov_trak_mdia_minf_stbl_stsd_xxxxVideo, Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_clli);
                                    Modified=true;
                                }
                            }

                            if (Modified)
                            {
                                Chunks->Chunk.Content.IsModified=true;
                                Chunks->Chunk.Content.Size_IsModified=true;
                                Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                                Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                                Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.IsModified=true;
                                Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.Size_IsModified=true;
                            }

                            Found=true;
                            break;
                        }
                        trak_Index++;
                    }
                }
                if (Found)
                    break;
            }
        }
    }

    // Modify mdhd in all audio tracks
    if (Chunks->Global->moov_trak_mdia_mdhd_Modified)
    {
        size_t trak_Index=0;
        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                for (size_t Pos2=0; Pos2<Chunks->Subs[Pos]->Subs.size(); Pos2++)
                {
                    if (Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Header.Name==Elements::moov_trak)
                    {
                        if(trak_Index<Chunks->Global->moov_trak.size() && Chunks->Global->moov_trak[trak_Index]->IsSound)
                        {
                            Chunks->Chunk.Content.IsModified=true;
                            Chunks->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_mdhd);
                        }
                        trak_Index++;
                    }
                }
            }
        }
    }
    // Modify chan in all audio tracks
    if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan_Modified)
    {
        size_t trak_Index=0;
        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                for (size_t Pos2=0; Pos2<Chunks->Subs[Pos]->Subs.size(); Pos2++)
                {
                    if (Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Header.Name==Elements::moov_trak)
                    {
                        if(trak_Index<Chunks->Global->moov_trak.size() && Chunks->Global->moov_trak[trak_Index]->IsSound)
                        {
                            Chunks->Chunk.Content.IsModified=true;
                            Chunks->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Content.Size_IsModified=true;
                            Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_mdia, Elements::moov_trak_mdia_minf,
                                                                  Elements::moov_trak_mdia_minf_stbl,
                                                                  Elements::moov_trak_mdia_minf_stbl_stsd,
                                                                  Elements::moov_trak_mdia_minf_stbl_stsd_xxxxSound,
                                                                  Elements::moov_trak_mdia_minf_stbl_stsd_xxxx_chan);
                        }
                        trak_Index++;
                    }
                }
            }
        }
    }

    //Remove timecode tracks and chunks, after the modification of the other tracks because they are found by their position
    if (Chunks->Global->TimeCode_Track_Delete)
    {
        size_t trak_Index=0;
        for (size_t Pos=0; Pos<Chunks->Subs.size(); Pos++)
        {
            if (Chunks->Subs[Pos]->Chunk.Header.Name==Elements::moov)
            {
                for (size_t Pos2=0; Pos2<Chunks->Subs[Pos]->Subs.size(); Pos2++)
                {
                    for (size_t Pos3=0; Pos3<Chunks->Subs[Pos]->Subs[Pos2]->Subs.size(); Pos3++)
                    {
                        if (Chunks->Subs[Pos]->Subs[Pos2]->Subs[Pos3]->Chunk.Header.Name==Elements::moov_trak_tref)
                        {
                            for (size_t Pos4=0; Pos4<Chunks->Subs[Pos]->Subs[Pos2]->Subs[Pos3]->Subs.size(); Pos4++)
                            {
                                if (Chunks->Subs[Pos]->Subs[Pos2]->Subs[Pos3]->Subs[Pos4]->Chunk.Header.Name==Elements::moov_trak_tref_tmcd)
                                {
                                    Chunks->Subs[Pos]->Subs[Pos2]->Modify(Elements::moov_trak_tref, Elements::moov_trak_tref_tmcd);
                                    Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                                    Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                                    Chunks->Chunk.Content.IsModified=true;
                                    Chunks->Chunk.Content.Size_IsModified=true;
                                    break;
                                }
                            }
                        }
                    }

                    if (Chunks->Subs[Pos]->Subs[Pos2]->Chunk.Header.Name==Elements::moov_trak)
                    {
                        if (trak_Index<Chunks->Global->moov_trak.size() && Chunks->Global->moov_trak[trak_Index]->IsTimeCode)
                        {
                            delete Chunks->Subs[Pos]->Subs[Pos2];
                            Chunks->Subs[Pos]->Subs.erase(Chunks->Subs[Pos]->Subs.begin()+Pos2);
                            Pos2--; // The next atom has now this position
                            Chunks->Subs[Pos]->Chunk.Content.IsModified=true;
                            Chunks->Subs[Pos]->Chunk.Content.Size_IsModified=true;
                            Chunks->Chunk.Content.IsModified=true;
                            Chunks->Chunk.Content.Size_IsModified=true;
                        }
                        trak_Index++;
                    }
                }
            }
        }
    }

    //Write only if modified
    if (!Chunks->IsModified())
    {
        Information<<Chunks->Global->File_Name.To_Local()<<": Nothing to do"<<endl;

        CriticalSectionLocker(Chunks->Global->CS);
        Chunks->Global->Progress=1;

        return true;
    }

    //Opening files
    if (!Chunks->Global->In.Open(Chunks->Global->File_Name))
    {
        Errors<<Chunks->Global->File_Name.To_Local()<<": File does not exist anymore"<<endl;
        PerFile_Error<<"File does not exist anymore";
        return false;
    }

    #ifdef MACSTORE
    if (Chunks->Global->Temp_Name.size())
        Chunks->Global->Temp_Name=__T("");

    if (Chunks->Global->Temp_Path.size())
    {
        if (Dir::Exists(Chunks->Global->Temp_Path))
            deleteTemporaryDirectory(Chunks->Global->Temp_Path.To_UTF8().c_str());

        Chunks->Global->Temp_Path=__T("");
    }
    #endif
    //Parsing
    try
    {
        Chunks->Write();
    }
    catch (exception_canceled &)
    {
        Chunks->Global->In.Close();
        Chunks->Global->Out.Close();
        #ifdef MACSTORE
        if (Chunks->Global->Temp_Path.size() && Chunks->Global->Temp_Name.size())
            File::Delete(Chunks->Global->Temp_Path+Chunks->Global->Temp_Name);

        if (Chunks->Global->Temp_Name.size())
            Chunks->Global->Temp_Name=__T("");

        if (Chunks->Global->Temp_Path.size())
        {
            if (Dir::Exists(Chunks->Global->Temp_Path))
                deleteTemporaryDirectory(Chunks->Global->Temp_Path.To_UTF8().c_str());

            Chunks->Global->Temp_Path=__T("");
        }
        #endif
        CriticalSectionLocker(Chunks->Global->CS);
        File_IsCanceled=true;
        Chunks->Global->Canceling=false;
        return false;
    }
    catch (exception &e)
    {
        Chunks->Global->In.Close();
        Chunks->Global->Out.Close();
        Errors<<Chunks->Global->File_Name.To_Local() <<": "<<e.what()<<endl;
        PerFile_Error << e.what();
        return false;
    }

    //Log
    Information<<(Chunks?Chunks->Global->File_Name.To_Local() :"")<<": Is modified"<<endl;

    CriticalSectionLocker(Chunks->Global->CS);
    Chunks->Global->Progress=1;

    return true;
}

//***************************************************************************
// Per Item
//***************************************************************************

//---------------------------------------------------------------------------
string mp4_Handler::Get(const string &Field)
{
    if (Field=="com.universaladid.idregistry" || Field == "com.universaladid.idvalue")
    {
        if (!Chunks || !Chunks->Global || !Chunks->Global->moov_meta_ilst)
            return string();

        // Searching value
        for (const auto& Item : Chunks->Global->moov_meta_ilst->Items)
            if (Item.data_Size && Chunks->Global->moov_meta_keys->Keys[Item.name-1].Is(Field))
                return Item.value.substr(Item.data_Pos+16, Item.data_Size-16);

        return string();
    }
    else if (Field=="clef")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_tapt_clef.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex]->Width << "x"
                            << Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex]->Height;
        return ss.str();
    }
    else if (Field=="prof")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_tapt_prof.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex]->Width << "x"
                            << Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex]->Height;
        return ss.str();
    }
    else if (Field=="enof")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_tapt_enof.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex]->Width << "x"
                            << Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex]->Height;
        return ss.str();
    }
    else if (Field=="stsd_xxxxvideo_version")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo[Chunks->Global->moov_trak_FirstVideoIndex]->Version;
        return ss.str();
    }
    else if (Field=="temporal_quality")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo[Chunks->Global->moov_trak_FirstVideoIndex]->TemporalQuality;
        return ss.str();
    }
    else if (Field=="fiel")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << (uint16_t)Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex]->Fields << ","
                            << (uint16_t)Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex]->Detail;
        return ss.str();
    }
    else if (Field=="colr")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Primaries << ","
                            << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Transfer << ","
                            << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Matrix;
        return ss.str();
    }
    else if (Field=="gama")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << setprecision(3) << fixed << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama[Chunks->Global->moov_trak_FirstVideoIndex]->Gamma;
        return ss.str();
    }
    else if (Field=="pasp")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex]->hSpacing << ":"
                            << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex]->vSpacing;
        return ss.str();
    }
    else if (Field=="display_primaries")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss;
        for (size_t c = 0; c < Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Primaries.size(); c++)
            ss << (c ? "," : "") << setprecision(3) << fixed << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Primaries[mp4_mdcv_Primaries_Order[c]];

        return ss.str();
    }
    else if (Field=="luminance")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss;
        ss << setprecision(4) << fixed << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Luminance[0] << ","
           << setprecision(4) << fixed << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Luminance[1];

        return ss.str();
    }
    else if (Field=="maximum_content_light_level")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss;
        ss << setprecision(4) << fixed << round(Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]->maximum_content_light_level);

        return ss.str();
    }
    else if (Field=="maximum_frame_average_light_level")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss;
        ss << setprecision(4) << fixed << round(Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]->maximum_frame_average_light_level);

        return ss.str();
    }
    else if (Field=="tmcd")
    {
        if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.empty() || Chunks->Global->TimeCode_Track_Delete)
            return string();

        {
            size_t FirstVideoIndex=Chunks->Global->moov_trak_FirstVideoIndex;
            if (FirstVideoIndex==(size_t)-1)
                return "Present";

            if (Chunks->Global->moov_trak_tref_tmcd.find(FirstVideoIndex)==Chunks->Global->moov_trak_tref_tmcd.end())
                return "Present";

            size_t TimeCodeTrack_Index=tref_tmcd_trak_Index(Chunks->Global);

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.find(TimeCodeTrack_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.end())
                return "Present";

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd[TimeCodeTrack_Index]->EntryCount!=1)
                return "Present";

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stco.find(TimeCodeTrack_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stco.end())
                return "Present";

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stco[TimeCodeTrack_Index]->Entries.size()!=1)
                return "Present";

            int32u FramesPerSecond=tmcd_FramesPerSecond(Chunks->Global, TimeCodeTrack_Index);
            if (!FramesPerSecond)
                return "Present";

            int32u FrameCount;
            if (Chunks->Global->mdat && Chunks->Global->mdat->Position_Offset!=(int64u)-1)
                FrameCount=Chunks->Global->mdat->Position; // New value, it may not be in the file
            else
            {
                // Read the frame count from file
                int64u FileOffset=Chunks->Global->moov_trak_mdia_minf_stbl_stco[TimeCodeTrack_Index]->Entries[0];
                if (Chunks->Global->File_Size<4 || FileOffset>Chunks->Global->File_Size-4)
                    return "Present";

                File F;
                if (!F.Open(Chunks->Global->File_Name))
                    return "Present";
                if (!F.GoTo(FileOffset))
                    return "Present";
                uint8_t Buf[4];
                if (F.Read(Buf, 4)!=4)
                    return "Present";
                FrameCount=((int32u)Buf[0]<<24)|((int32u)Buf[1]<<16)|((int32u)Buf[2]<<8)|Buf[3];
            }

            bool IsDropFrame=(Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[TimeCodeTrack_Index]->Flags & 0x01)!=0;

            // Decode frame count to HH:MM:SS:FF
            int32u H, M, S, F_val;
            if (IsDropFrame)
            {
                // SMPTE drop-frame decode
                int32u DroppedPerMinute=mp4_TimeCode_Dropped(FramesPerSecond);
                int32u FramesPerNonDropTenMin=(int32u)FramesPerSecond*600-9*DroppedPerMinute;
                int32u D=FrameCount/FramesPerNonDropTenMin;
                int32u M_rem=FrameCount%FramesPerNonDropTenMin;
                int32u FramesPerNonDropMin=(int32u)FramesPerSecond*60-DroppedPerMinute;
                int32u M_unit;
                if (M_rem < DroppedPerMinute)
                    M_unit=0;
                else
                    M_unit=(M_rem-DroppedPerMinute)/FramesPerNonDropMin;
                int32u AdjustedFrame=FrameCount+DroppedPerMinute*(9*D+M_unit);
                H=AdjustedFrame/(FramesPerSecond*3600);
                M=(AdjustedFrame/(FramesPerSecond*60))%60;
                S=(AdjustedFrame/FramesPerSecond)%60;
                F_val=AdjustedFrame%FramesPerSecond;
            }
            else
            {
                H=FrameCount/(FramesPerSecond*3600);
                M=(FrameCount/(FramesPerSecond*60))%60;
                S=(FrameCount/FramesPerSecond)%60;
                F_val=FrameCount%FramesPerSecond;
            }

            stringstream ss;
            ss << setw(2) << setfill('0') << H << ":"
               << setw(2) << setfill('0') << M << ":"
               << setw(2) << setfill('0') << S << (IsDropFrame ? ";" : ":")
               << setw(2) << setfill('0') << F_val;
            return ss.str();
        }

        return "Present";
    }
    else if (Field=="lang")
    {
        stringstream ss;
        size_t Index=0;

        for (size_t Pos=0; Pos<Chunks->Global->moov_trak.size(); Pos++)
        {
            if (!Chunks->Global->moov_trak[Pos]->IsSound)
                continue;

            if (!ss.str().empty())
                ss << ",";

            ss << Index << "=";

            map<size_t, mp4_Base::global::block_moov_trak_mdia_mdhd*>::iterator It=Chunks->Global->moov_trak_mdia_mdhd.find(Pos);
            if (It!=Chunks->Global->moov_trak_mdia_mdhd.end())
               ss << It->second->Language;
            else
                ss << "ABSENT";
            Index++;
        }
        return ss.str();
    }
    else if (Field=="chan")
    {
        json Json;

        size_t Index=0;
        for (size_t Pos=0; Pos<Chunks->Global->moov_trak.size(); Pos++)
        {
            if (!Chunks->Global->moov_trak[Pos]->IsSound)
                continue;

            string Key=to_string(Index++);
            Json[Key]=json::object();

            auto It=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.find(Pos);
            if (It!=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end())
            {
                Json[Key]["layout"]=mp4_chan_ChannelLayout(It->second->ChannelLayoutTag);

                string Descriptions;
                for (auto& Description : It->second->Descriptions)
                {
                    if (!Descriptions.empty())
                        Descriptions+="+";

                    Descriptions+=mp4_chan_ChannelDescription(Description.ChannelLabel);
                }

                if (!Descriptions.empty())
                    Json[Key]["descriptions"]=Descriptions;
            }
        }

        return Json.dump();
    }
    else if (Field=="clap")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss;
        ss << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Width_Num;
        if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Width_Den!=1)
            ss << ":" << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Width_Den;
        ss << "," << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Height_Num;
        if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Height_Den!=1)
            ss << ":" << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Height_Den;
        ss << "," << (int32_t)Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Horizontal_Offset_Num;
        if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Horizontal_Offset_Den!=1)
            ss << ":" << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Horizontal_Offset_Den;
        ss << "," << (int32_t)Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Vertical_Offset_Num;
        if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Vertical_Offset_Den!=1)
            ss << ":" << Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Vertical_Offset_Den;

        return ss.str();
    }
    else if (Field=="wscale")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 ||
            !Chunks->Global->moov_trak_tkhd.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return string();

        stringstream ss; ss << setprecision(3) << fixed << Chunks->Global->moov_trak_tkhd[Chunks->Global->moov_trak_FirstVideoIndex]->Matrix[0];
        return ss.str();
    }

    mp4_Base::global::block_strings** Chunk_Strings=block_strings_Get(Field);
    if (!Chunk_Strings || !*Chunk_Strings)
        return string();
    
    return Get(Field_Get(Field), *Chunk_Strings);
}

//---------------------------------------------------------------------------
bool mp4_Handler::Set(const string &Field, const string &Value, bool Simulate)
{
    size_t Error_Size=PerFile_Error.str().size();
    if (Set_Internal(Field, Value, Simulate))
        return true;

    //Reason, if there is no specific one
    if (PerFile_Error.str().size()==Error_Size)
    {
        size_t FirstVideoIndex=Chunks->Global->moov_trak_FirstVideoIndex;
        PerFile_Error << "Cannot set " << Field << "; ";
        if (Field!="lang" && Field!="chan" && (FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present))
            PerFile_Error << "no supported video track is present";
        else
            PerFile_Error << "value is not valid";
    }
    PerFile_Error << endl;

    return false;
}

//---------------------------------------------------------------------------
bool mp4_Handler::Set_Internal(const string &Field, const string &Value, bool Simulate)
{
    //Integrity
    if (Chunks==NULL)
    {
        Errors<<"(No file name): Internal error"<<endl;
        PerFile_Error << "Internal error";
        return false;
    }

    //Setting it
    vector<double> Numbers;
    if (Field=="com.universaladid.idregistry" || Field == "com.universaladid.idvalue")
    {
        if (Chunks->Global->moov_meta_IsOther && !Chunks->Global->moov_meta_hdlr)
        {
            PerFile_Error << "Cannot set " << Field << "; there is already a meta box having another kind of metadata";
            return false;
        }

            if (Simulate)
                return true;

        if (!Chunks->Global->moov_meta_hdlr)
            Chunks->Global->moov_meta_hdlr=new mp4_Base::global::block_moov_meta_hdlr;
        if (!Chunks->Global->moov_meta_keys)
            Chunks->Global->moov_meta_keys=new mp4_Base::global::block_moov_meta_keys;
        if (!Chunks->Global->moov_meta_ilst)
            Chunks->Global->moov_meta_ilst=new mp4_Base::global::block_moov_meta_ilst;
        Chunks->Global->moov_meta_hdlr_Modified=true;
        Chunks->Global->moov_meta_keys_Modified=true;
        Chunks->Global->moov_meta_ilst_Modified=true;

        int8u Header[16];
        int32u2BigEndian(Header, (int32u)(16+Value.size()));
        int32u2BigEndian(Header+4, 0x64617461); //data
        int32u2BigEndian(Header+8, 0x00000001); //UTF-8
        int32u2BigEndian(Header+12, 0x00000000); //No locale
        string Data=string((const char*)Header, 16)+Value;

        // Replacing value
        auto& Keys=Chunks->Global->moov_meta_keys->Keys;
        auto& Items=Chunks->Global->moov_meta_ilst->Items;
        for (auto& Item : Items)
            if (Item.data_Size && Keys[Item.name-1].Is(Field))
            {
                Item.value.replace(Item.data_Pos, Item.data_Size, Data);
                Item.data_Size=Data.size();
                return true;
            }

        // Adding value, its key may be already present
        size_t Key_Pos=0;
        while (Key_Pos<Keys.size() && !Keys[Key_Pos].Is(Field))
            Key_Pos++;
        if (Key_Pos>=Keys.size())
            Keys.push_back(mp4_Base::global::block_moov_meta_key(0x6D647461, Field)); //mdta
        Items.push_back(mp4_Base::global::block_moov_meta_list((int32u)(Key_Pos+1), Data, Data.size()));
        return true;
    }
    else if (Field=="clef" || Field=="prof" || Field=="enof")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double Width=Numbers[0], Height=Numbers[1];

        if (!Simulate && Field=="clef")
        {
            if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1)
                return false;

            if (!Chunks->Global->moov_trak_tapt_clef.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_tapt_xxxx();

            Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex]->Width=Width;
            Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex]->Height=Height;
            Chunks->Global->moov_trak_tapt_clef_Modified=true;
        }
        else if (!Simulate && Field=="prof")
        {
            if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1)
                return false;

            if (!Chunks->Global->moov_trak_tapt_prof.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_tapt_xxxx();

            Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex]->Width=Width;
            Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex]->Height=Height;
            Chunks->Global->moov_trak_tapt_prof_Modified=true;
        }
        else if (!Simulate && Field=="enof")
        {
            if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1)
                return false;

            if (!Chunks->Global->moov_trak_tapt_enof.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_tapt_xxxx();

            Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex]->Width=Width;
            Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex]->Height=Height;
            Chunks->Global->moov_trak_tapt_enof_Modified=true;
        }
        return true;
    }

    else if (Field=="stsd_xxxxvideo_version")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        uint16_t Version=(uint16_t)Numbers[0];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo.count(Chunks->Global->moov_trak_FirstVideoIndex))
                return false;

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo[Chunks->Global->moov_trak_FirstVideoIndex]->Version=Version;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Modified=true;
        }
        return true;
    }

    else if (Field=="temporal_quality")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        uint32_t Quality=(uint32_t)Numbers[0];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo.count(Chunks->Global->moov_trak_FirstVideoIndex))
                return false;

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo[Chunks->Global->moov_trak_FirstVideoIndex]->TemporalQuality=Quality;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Modified=true;
        }
        return true;
    }

    else if (Field=="fiel")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        uint8_t Fields=(uint8_t)Numbers[0], Detail=(uint8_t)Numbers[1];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_fiel();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex]->Fields=Fields;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex]->Detail=Detail;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel_Modified=true;
        }
        return true;
    }
    else if (Field=="colr")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        uint16_t Primaries=(uint16_t)Numbers[0], Transfer=(uint16_t)Numbers[1], Matrix=(uint16_t)Numbers[2];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_colr();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Primaries=Primaries;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Transfer=Transfer;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex]->Matrix=Matrix;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr_Modified=true;
        }
        return true;
    }
    else if (Field=="gama")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double Gamma=Numbers[0];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_gama();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama[Chunks->Global->moov_trak_FirstVideoIndex]->Gamma=Gamma;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama_Modified=true;
        }
        return true;
    }
    else if (Field=="pasp")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        uint32_t hSpacing=(uint32_t)Numbers[0], vSpacing=(uint32_t)Numbers[1];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_pasp();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex]->hSpacing=hSpacing;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex]->vSpacing=vSpacing;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp_Modified=true;
        }
        return true;
    }
    else if (Field=="display_primaries")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv();

            for (size_t c=0; c<8; c++)
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Primaries[mp4_mdcv_Primaries_Order[c]]=Numbers[c];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv_Modified=true;
        }
        return true;
    }
    else if (Field=="luminance")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double max=Numbers[0], min=Numbers[1];
        if (max < min)
            swap(max, min);

        if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex)) // Check if primaries values are present
        {
            PerFile_Error << "Cannot set luminance; display primaries are not present";
            return false;
        }

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Luminance[0]=max;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex]->Luminance[1]=min;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv_Modified=true;
        }
        return true;
    }
    else if (Field=="maximum_content_light_level")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double max=Numbers[0];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_clli();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]->maximum_content_light_level=max;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli_Modified=true;
        }
        return true;
    }
    else if (Field=="maximum_frame_average_light_level")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double max=Numbers[0];

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_clli();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex]->maximum_frame_average_light_level=max;
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli_Modified=true;
        }
        return true;
    }
    else if (Field=="hdr_data_from_xml")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        // Get the numbers of an element, separated by a comma, the position in the parent is not changed
        auto Text_Get=[](tfsxml_string Parent, const char* Name, string& Text) -> bool
        {
            tfsxml_string result;
            if (tfsxml_last_named(&Parent, &result, Name) || tfsxml_value(&Parent, &result))
                return false;

            // They are separated by spaces or by a comma in the file, depending on the version of the format
            istringstream iss(string(result.buf, result.len));
            string Number;
            Text.clear();
            while (iss >> Number)
                Text+=(Text.empty() || Text.back()==',' || Number[0]==',' ? "" : ",")+Number;
            return true;
        };

        tfsxml_string tfsxml_priv, tfsxml_priv_backup, result;
        if (tfsxml_init(&tfsxml_priv, (const void*)Value.c_str(), (int)Value.size()) ||
            tfsxml_last_named(&tfsxml_priv, &result, "DolbyLabsMDF") || tfsxml_enter(&tfsxml_priv) ||
            tfsxml_last_named(&tfsxml_priv, &result, "Outputs") || tfsxml_enter(&tfsxml_priv) ||
            tfsxml_last_named(&tfsxml_priv, &result, "Output") || tfsxml_enter(&tfsxml_priv) ||
            tfsxml_last_named(&tfsxml_priv, &result, "Video") || tfsxml_enter(&tfsxml_priv) ||
            tfsxml_last_named(&tfsxml_priv, &result, "Track") || tfsxml_enter(&tfsxml_priv))
            return false;

        tfsxml_priv_backup = tfsxml_priv;

        // 0 is the value of an unknown light level
        string MaxCLL="0", MaxFALL="0";
        HdrDataFromXmlHasLightLevels=false;
        if (!tfsxml_last_named(&tfsxml_priv, &result, "Level6") && !tfsxml_enter(&tfsxml_priv))
        {
            bool MaxCLL_Present=Text_Get(tfsxml_priv, "MaxCLL", MaxCLL);
            bool MaxFALL_Present=Text_Get(tfsxml_priv, "MaxFALL", MaxFALL);
            HdrDataFromXmlHasLightLevels=MaxCLL_Present || MaxFALL_Present;
        }

        tfsxml_priv = tfsxml_priv_backup;

        if (tfsxml_last_named(&tfsxml_priv, &result, "PluginNode") || tfsxml_enter(&tfsxml_priv) ||
            tfsxml_last_named(&tfsxml_priv, &result, "DVGlobalData") || tfsxml_enter(&tfsxml_priv))
            return false;

        bool display_found = false;
        while (!tfsxml_next_named(&tfsxml_priv, &result, "MasteringDisplay"))
        {
            if (HdrDataFromXmlId!=(size_t)-1)
            {
                tfsxml_string tfsxml_priv_local = tfsxml_priv, result_local = result;
                if (tfsxml_enter(&tfsxml_priv_local) ||
                    tfsxml_last_named(&tfsxml_priv_local, &result_local, "ID") ||
                    tfsxml_value(&tfsxml_priv_local, &result_local))
                    continue;

                string tmp(result_local.buf, result_local.len);
                size_t id = 0;
                if (sscanf(tmp.c_str(), "%lu", &id)!=1)
                    continue;

                if (id == HdrDataFromXmlId)
                {
                    display_found = true;
                    break;
                }
            }
            else
            {
                tfsxml_string tfsxml_priv_local = tfsxml_priv, result_local = result;
                if (tfsxml_next_named(&tfsxml_priv_local, &result_local, "MasteringDisplay"))
                {
                    display_found = true;
                    break;
                }
            }
        }

        if (!display_found)
            return false;

        if (tfsxml_enter(&tfsxml_priv))
            return false;

        string Red, Green, Blue, WhitePoint, Max, Min;
        tfsxml_priv_backup = tfsxml_priv;
        if (tfsxml_last_named(&tfsxml_priv, &result, "Primaries") || tfsxml_enter(&tfsxml_priv) ||
            !Text_Get(tfsxml_priv, "Red", Red) ||
            !Text_Get(tfsxml_priv, "Green", Green) ||
            !Text_Get(tfsxml_priv, "Blue", Blue) ||
            !Text_Get(tfsxml_priv_backup, "WhitePoint", WhitePoint) ||
            !Text_Get(tfsxml_priv_backup, "PeakBrightness", Max) ||
            !Text_Get(tfsxml_priv_backup, "MinimumBrightness", Min))
            return false;

        // Nothing is modified if there is an invalid value
        string Primaries=Red+','+Green+','+Blue+','+WhitePoint;
        string Luminance=Max+','+Min;
        if (!mp4_Numbers("display_primaries", Primaries, Numbers) ||
            !mp4_Numbers("luminance", Luminance, Numbers) ||
            !mp4_Numbers("maximum_content_light_level", MaxCLL, Numbers) ||
            !mp4_Numbers("maximum_frame_average_light_level", MaxFALL, Numbers))
            return false;

        if (Simulate)
            return true;

        return Set("display_primaries", Primaries) && Set("luminance", Luminance) &&
               (!HdrDataFromXmlHasLightLevels || (Set("maximum_content_light_level", MaxCLL) && Set("maximum_frame_average_light_level", MaxFALL)));
    }
    else if (Field=="clap")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 || !Chunks->Global->moov_trak[Chunks->Global->moov_trak_FirstVideoIndex]->moov_trak_mdia_minf_stbl_stsd_xxxxVideo_Present)
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;

        if (!Simulate)
        {
            if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap.count(Chunks->Global->moov_trak_FirstVideoIndex))
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_clap();

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Width_Num=(uint32_t)Numbers[0];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Width_Den=(uint32_t)Numbers[1];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Height_Num=(uint32_t)Numbers[2];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Aperture_Height_Den=(uint32_t)Numbers[3];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Horizontal_Offset_Num=(uint32_t)(int64_t)Numbers[4];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Horizontal_Offset_Den=(uint32_t)Numbers[5];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Vertical_Offset_Num=(uint32_t)(int64_t)Numbers[6];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex]->Vertical_Offset_Den=(uint32_t)Numbers[7];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap_Modified=true;
        }
        return true;
    }

    else if (Field=="tmcd")
    {
        size_t TimeCodeTrack_Index=(size_t)-1;

        if (!Chunks->Global->mdat)
        {
            PerFile_Error << "Cannot set tmcd; mdat box is not present";
            return false;
        }

        if (Chunks->Global->moov_trak_mdia_minf_stbl_stts.find(Chunks->Global->moov_trak_FirstVideoIndex)==Chunks->Global->moov_trak_mdia_minf_stbl_stts.end())
        {
            PerFile_Error << "Cannot set tmcd; stts box is not present in the video track";
            return false;
        }

        if (Chunks->Global->moov_trak_mdia_mdhd.find(Chunks->Global->moov_trak_FirstVideoIndex)==Chunks->Global->moov_trak_mdia_mdhd.end())
        {
            PerFile_Error << "Cannot set tmcd; mdhd box is not present in the video track";
            return false;
        }

        if (!Chunks->Global->moov_trak_mdia_mdhd[Chunks->Global->moov_trak_FirstVideoIndex]->TimeScale)
        {
            PerFile_Error << "Cannot set tmcd; invalid time scale in mdhd box of the video track";
            return false;
        }

        if (Chunks->Global->moov_trak_tref_tmcd.find(Chunks->Global->moov_trak_FirstVideoIndex)!=Chunks->Global->moov_trak_tref_tmcd.end())
        {
            TimeCodeTrack_Index=tref_tmcd_trak_Index(Chunks->Global);

            if (TimeCodeTrack_Index==(size_t)-1)
            {
                PerFile_Error << "Cannot set tmcd; invalid timecode track referenced in tref box";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.find(TimeCodeTrack_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd.end())
            {
                PerFile_Error << "Cannot set tmcd; stsd box is not present in the timecode track";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd[TimeCodeTrack_Index]->EntryCount!=1)
            {
                PerFile_Error << "Cannot set tmcd; stsd box of the timecode track must contain exactly one entry";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsz.find(TimeCodeTrack_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stsz.end())
            {
                PerFile_Error << "Cannot set tmcd; stsz box is not present in the timecode track";
                return false;
            }

            if(Chunks->Global->moov_trak_mdia_minf_stbl_stco.find(TimeCodeTrack_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stco.end())
            {
                PerFile_Error << "Cannot set tmcd; stco box is not present in the timecode track";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stsz[TimeCodeTrack_Index]->SampleCount!=1)
            {
                PerFile_Error << "Cannot set tmcd; multiples samples in the stsz box of the timecode track are not supported";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stts[Chunks->Global->moov_trak_FirstVideoIndex]->Entries.empty())
            {
                PerFile_Error << "Cannot set tmcd; stts box of the video track must contain at least one entry";
                return false;
            }

            if (Chunks->Global->moov_trak_mdia_minf_stbl_stco[TimeCodeTrack_Index]->Entries.size()!=1)
            {
                PerFile_Error << "Cannot set tmcd; stco box of the timecode track must contain exactly one entry";
                return false;
            }

            int64u SampleOffset=Chunks->Global->moov_trak_mdia_minf_stbl_stco[TimeCodeTrack_Index]->Entries[0];
            if (SampleOffset<Chunks->Global->mdat->File_Offset_Begin ||
                SampleOffset>Chunks->Global->mdat->File_Offset_End ||
                Chunks->Global->mdat->File_Offset_End-SampleOffset<4)
            {
                PerFile_Error << "Cannot set tmcd; stco entry of the timecode track points outside of the mdat box";
                return false;
            }
        }
        else if (Chunks->Global->mdat->Count>1)
        {
            PerFile_Error << "Cannot set tmcd; creating a timecode track is not supported when multiple mdat boxes are present";
            return false;
        }
        else if (Chunks->Global->moov_trak_tkhd.find(Chunks->Global->moov_trak_FirstVideoIndex)==Chunks->Global->moov_trak_tkhd.end())
        {
            PerFile_Error << "Cannot set tmcd; tkhd box is not present in the video track";
            return false;
        }

        int32u VideoTimeScale=Chunks->Global->moov_trak_mdia_mdhd[Chunks->Global->moov_trak_FirstVideoIndex]->TimeScale;
        const vector<mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts::entry>& SttsEntries=Chunks->Global->moov_trak_mdia_minf_stbl_stts[Chunks->Global->moov_trak_FirstVideoIndex]->Entries;

        int32u FramesPerSecond=tmcd_FramesPerSecond(Chunks->Global, TimeCodeTrack_Index);
        if (!FramesPerSecond || FramesPerSecond>0xFF)
        {
            PerFile_Error << "Cannot set tmcd; frame rate of the video track is not supported";
            return false;
        }

        bool IsDropFrame=false;
        int64u TimeCodeFrameNumber=mp4_TimeCode_FrameNumber(Value, FramesPerSecond, IsDropFrame);
        if (TimeCodeFrameNumber==(int64u)-1)
        {
            PerFile_Error << "Cannot set tmcd; timecode " << Value << " does not exist at " << FramesPerSecond << " frames per second";
            return false;
        }

        if (!Simulate)
        {
            const int32u flags_DropFrameMask=0x00000001;
            Chunks->Global->mdat->Position=(int32u)TimeCodeFrameNumber;

            if (Chunks->Global->moov_trak_tref_tmcd.find(Chunks->Global->moov_trak_FirstVideoIndex)==Chunks->Global->moov_trak_tref_tmcd.end())
            {
                Chunks->Global->moov_trak_tref_tmcd[Chunks->Global->moov_trak_FirstVideoIndex]=new mp4_Base::global::block_moov_trak_tref_tmcd();

                Chunks->Global->moov_trak_tref_tmcd[Chunks->Global->moov_trak_FirstVideoIndex]->TrackID=(int32u)-1; // Updated later
                Chunks->Global->moov_trak_tref_tmcd_Modified=true;

                int64u TrackDuration=Chunks->Global->moov_trak_tkhd[Chunks->Global->moov_trak_FirstVideoIndex]->Duration; // In time scale of the movie
                int32u TotalSampleDuration=(int32u)min(stts_TotalSampleDuration(SttsEntries), (int64u)0xFFFFFFFF); // In time scale of the media
                int32u FrameTimeScale=VideoTimeScale;
                int32u FrameDuration=stts_SampleDuration(SttsEntries);
                if (!FrameDuration || ((int64u)FrameTimeScale+FrameDuration/2)/FrameDuration!=FramesPerSecond) // e.g. variable frame rate
                {
                    FrameTimeScale=FramesPerSecond;
                    FrameDuration=1;
                }

                // mdat
                Chunks->Global->mdat->Position_Offset=Chunks->Global->mdat->File_Offset_End;

                // tkhd, this will trigger the creation of a new timecode track during the save process
                Chunks->Global->moov_trak_tkhd[(size_t)-1]=new mp4_Base::global::block_moov_trak_tkhd();
                Chunks->Global->moov_trak_tkhd[(size_t)-1]->Version=TrackDuration>0xFFFFFFFF?1:0;
                Chunks->Global->moov_trak_tkhd[(size_t)-1]->Flags=0x00000002;
                Chunks->Global->moov_trak_tkhd[(size_t)-1]->TrackID=(int32u)-1; // Updated later
                Chunks->Global->moov_trak_tkhd[(size_t)-1]->Duration=TrackDuration;
                Chunks->Global->moov_trak_tkhd_Modified=true;

                // elst, with the empty edits at the beginning of the video track
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]=new mp4_Base::global::block_moov_trak_edts_elst();
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Version=TrackDuration>0xFFFFFFFF?1:0;
                if (Chunks->Global->moov_trak_edts_elst.count(Chunks->Global->moov_trak_FirstVideoIndex))
                    for (const auto& Entry : Chunks->Global->moov_trak_edts_elst[Chunks->Global->moov_trak_FirstVideoIndex]->Entries)
                    {
                        if (Entry.MediaTime!=-1 || Entry.TrackDuration>=TrackDuration)
                            break;
                        Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.push_back(Entry);
                        TrackDuration-=Entry.TrackDuration;
                    }
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.push_back(mp4_Base::global::block_moov_trak_edts_elst::entry());
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.back().TrackDuration=TrackDuration;
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.back().MediaTime=0;
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.back().MediaRateInteger=1;
                Chunks->Global->moov_trak_edts_elst[(int64u)-1]->Entries.back().MediaRateFraction=0;
                Chunks->Global->moov_trak_edts_elst_Modified=true;

                // mdhd
                Chunks->Global->moov_trak_mdia_mdhd[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_mdhd();
                Chunks->Global->moov_trak_mdia_mdhd[(int64u)-1]->TimeScale=VideoTimeScale;
                Chunks->Global->moov_trak_mdia_mdhd[(int64u)-1]->Duration=TotalSampleDuration;
                Chunks->Global->moov_trak_mdia_mdhd_Modified=true;

                // hdlr (mdia)
                Chunks->Global->moov_trak_mdia_hdlr[(int64u)-1]=new mp4_Base::global::block_moov_trak_xxxx_hdlr();
                Chunks->Global->moov_trak_mdia_hdlr[(int64u)-1]->ComponentType=0x6D686C72; // mhlr
                Chunks->Global->moov_trak_mdia_hdlr[(int64u)-1]->ComponentSubtype=0x746D6364; // tmcd
                Chunks->Global->moov_trak_mdia_hdlr[(int64u)-1]->ComponentName="TimeCodeHandler";
                Chunks->Global->moov_trak_mdia_hdlr_Modified=true;

                // gmin
                Chunks->Global->moov_trak_mdia_minf_gmhd_gmin[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_gmhd_gmin();
                Chunks->Global->moov_trak_mdia_minf_gmhd_gmin_Modified=true;

                // text
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_gmhd_text();
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1]->Text.resize(36, 0);
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1]->Text[1]='\x01';
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1]->Text[17]='\x01';
                Chunks->Global->moov_trak_mdia_minf_gmhd_text[(int64u)-1]->Text[32]='\x40';
                Chunks->Global->moov_trak_mdia_minf_gmhd_text_Modified=true;

                // tcmi
                Chunks->Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_gmhd_tmcd_tcmi();
                Chunks->Global->moov_trak_mdia_minf_gmhd_tmcd_tcmi_Modified=true;

                // hdlr (minf)
                Chunks->Global->moov_trak_mdia_minf_hdlr[(int64u)-1]=new mp4_Base::global::block_moov_trak_xxxx_hdlr();
                Chunks->Global->moov_trak_mdia_minf_hdlr[(int64u)-1]->ComponentType=0x64686C72; // dhlr
                Chunks->Global->moov_trak_mdia_minf_hdlr[(int64u)-1]->ComponentSubtype=0x75726C20; // url%20
                Chunks->Global->moov_trak_mdia_minf_hdlr[(int64u)-1]->ComponentName="DataHandler";
                Chunks->Global->moov_trak_mdia_minf_hdlr_Modified=true;

                // dref
                Chunks->Global->moov_trak_mdia_minf_dinf_dref[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_dinf_dref();
                Chunks->Global->moov_trak_mdia_minf_dinf_dref[(int64u)-1]->EntryCount=1; // for url

                // url
                Chunks->Global->moov_trak_mdia_minf_dinf_dref_url[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_dinf_dref_url();
                Chunks->Global->moov_trak_mdia_minf_dinf_dref_url[(int64u)-1]->Flags=0x00000001; // Self-contained flag

                // stsd
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd();
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd[(int64u)-1]->EntryCount=1; //for tmcd
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_Modified=true;

                //tmcd (sample description)
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_tmcd();
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]->DataReferenceIndex=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]->Flags=IsDropFrame?flags_DropFrameMask:0;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]->TimeScale=FrameTimeScale;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]->FrameDuration=FrameDuration;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[(int64u)-1]->NumberOfFrames=FramesPerSecond;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd_Modified=true;

                // stts
                Chunks->Global->moov_trak_mdia_minf_stbl_stts[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts();
                Chunks->Global->moov_trak_mdia_minf_stbl_stts[(int64u)-1]->Entries.push_back(mp4_Base::global::block_moov_trak_mdia_minf_stbl_stts::entry());
                Chunks->Global->moov_trak_mdia_minf_stbl_stts[(int64u)-1]->Entries.back().SampleCount=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stts[(int64u)-1]->Entries.back().SampleDuration=TotalSampleDuration;
                Chunks->Global->moov_trak_mdia_minf_stbl_stts_Modified=true;

                // stsc
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsc();
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1]->Entries.push_back(mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsc::entry());
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1]->Entries.back().FirstChunk=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1]->Entries.back().SamplesPerChunk=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc[(int64u)-1]->Entries.back().SampleDescriptionIndex=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsc_Modified=true;

                // stsz
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsz();
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz[(int64u)-1]->SampleSize=4;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz[(int64u)-1]->SampleCount=1;
                Chunks->Global->moov_trak_mdia_minf_stbl_stsz_Modified=true;

                // stco
                Chunks->Global->moov_trak_mdia_minf_stbl_stco[(int64u)-1]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stco();
                Chunks->Global->moov_trak_mdia_minf_stbl_stco[(int64u)-1]->Entries.push_back(0);
                Chunks->Global->moov_trak_mdia_minf_stbl_stco[(int64u)-1]->Entries.back()=Chunks->Global->mdat->File_Offset_End;
                Chunks->Global->moov_trak_mdia_minf_stbl_stco_Modified=true;
            }
            else // A valid time code track already exists
            {
                Chunks->Global->mdat->Position_Offset=Chunks->Global->moov_trak_mdia_minf_stbl_stco[TimeCodeTrack_Index]->Entries[0];

                bool OriginalDropFrame=(Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[TimeCodeTrack_Index]->Flags&flags_DropFrameMask)!=0;
                if (IsDropFrame!=OriginalDropFrame)
                {
                    if (IsDropFrame)
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[TimeCodeTrack_Index]->Flags|=flags_DropFrameMask;
                    else
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd[TimeCodeTrack_Index]->Flags&=~flags_DropFrameMask;

                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_tmcd_Modified=true;
                }
            }
        }
        return true;
    }

    else if (Field=="lang")
    {
        bool Ok=true;

        size_t Start=0, End=0;
        do
        {
            End=Value.find(',', Start);
            string Current=Value.substr(Start, End!=string::npos?End-Start:string::npos);

            size_t Equal_Pos=Current.find('=');
            if (!Equal_Pos || Equal_Pos==string::npos || Equal_Pos+1==Current.size())
            {
                Ok=false;
                break;
            }

            uint32_t Track;
            uint16_t Code;
            bool Delete=false;
            bool Ignore=false;

            istringstream iss(Current.substr(0, Equal_Pos));
            iss >> Track;
            if (iss.fail() || !iss.eof())
            {
                Ok=false;
                break;
            }

            if (!mp4_mdhd_LanguageCode(Current.substr(Equal_Pos+1), Code, Ignore, Delete))
            {
                Ok=false;
                break;
            }

            size_t Index=0;
            size_t trak_Index=0;
            bool Found=false;
            for (size_t Pos=0; Pos<Chunks->Global->moov_trak.size(); Pos++)
            {
                if (!Chunks->Global->moov_trak[Pos]->IsSound)
                    continue;

                if (Index++==Track)
                {
                    trak_Index=Pos;
                    Found=true;
                    break;
                }
            }

            if (!Found)
            {
                PerFile_Error << "Cannot set " << Field << "; audio track " << Track << " is not present";
                Ok=false;
                continue;
            }

            if (!Chunks->Global->moov_trak[trak_Index]->IsSound)
            {
                Ok=false;
                continue;
            }

            if (!Simulate && !Ignore)
            {
                if (Chunks->Global->moov_trak_mdia_mdhd.find(trak_Index)!=Chunks->Global->moov_trak_mdia_mdhd.end())
                    Chunks->Global->moov_trak_mdia_mdhd[trak_Index]->Language=Code;
                else
                    Ok=false;
            }
        }
        while((Start=Value.find_first_not_of(',', End))!=string::npos);

        if (!Simulate && Ok)
            Chunks->Global->moov_trak_mdia_mdhd_Modified=true;

        return Ok;
    }

    else if (Field=="chan")
    {
        bool Ok=true;

        json Json = json::parse(Value, nullptr, false);
        if (Json.is_discarded() || !Json.is_object())
        {
            Ok=false;
            return Ok;
        }

        for (auto It : Json.items())
        {
            uint32_t Track;
            uint32_t Layout=0;
            vector<uint32_t> Codes;
            bool Ignore=false;
            bool Delete=false;

            istringstream iss(It.key());
            iss >> Track;
            if (iss.fail() || !iss.eof())
            {
                Ok=false;
                break;
            }

            if (It.value().find("descriptions")!=It.value().end())
            {
                if (!It.value()["descriptions"].is_string())
                {
                    Ok=false;
                    break;
                }

                if (!mp4_chan_ChannelCodes(It.value()["descriptions"], Codes, Ignore, Delete))
                {
                    Ok=false;
                    break;
                }
            }

            if (It.value().find("layout")!=It.value().end())
            {
                if (!It.value()["layout"].is_string())
                {
                    Ok=false;
                    break;
                }

                if (!mp4_chan_ChannelLayoutCode(It.value()["layout"], Layout))
                {
                    Ok=false;
                    break;
                }
            }

            size_t Index=0;
            size_t trak_Index=0;
            bool Found=false;
            for (size_t Pos=0; Pos<Chunks->Global->moov_trak.size(); Pos++)
            {
                if (!Chunks->Global->moov_trak[Pos]->IsSound)
                    continue;

                if (Index++==Track)
                {
                    trak_Index=Pos;
                    Found=true;
                    break;
                }
            }

            if (!Found)
            {
                PerFile_Error << "Cannot set " << Field << "; audio track " << Track << " is not present";
                Ok=false;
                continue;
            }

            if (!Chunks->Global->moov_trak[trak_Index]->IsSound)
            {
                Ok=false;
                continue;
            }

            if (!Simulate)
            {
                if (Delete)
                {
                    if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.find(trak_Index)!=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end())
                    {
                        delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index];
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.erase(trak_Index);
                    }

                    continue;
                }

                if (It.value().find("layout")!=It.value().end())
                {
                    if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.find(trak_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end())
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_chan;

                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->ChannelLayoutTag=Layout;
                }

                if (Layout==0 && !Codes.empty())
                {
                    if (Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.find(trak_Index)==Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end())
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]=new mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_chan;

                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->ChannelLayoutTag=Layout; //UseChannelDescriptions
                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->NumberChannelDescriptions=Codes.size();
                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->Descriptions.resize(Codes.size());
                    for (size_t Pos=0; Pos<Codes.size(); Pos++)
                        Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->Descriptions[Pos].ChannelLabel=Codes[Pos];
                }
                else if ((Layout!=0 || It.value().find("descriptions")!=It.value().end()) && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.find(trak_Index)!=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end())
                {
                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->NumberChannelDescriptions=0;
                    Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan[trak_Index]->Descriptions.clear();
                }
            }
        }

        if (!Simulate && Ok)
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan_Modified=true;

        return Ok;
    }


    else if (Field=="wscale")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex==(size_t)-1 ||
            !Chunks->Global->moov_trak_tkhd.count(Chunks->Global->moov_trak_FirstVideoIndex))
            return false;

        if (!mp4_Numbers(Field, Value, Numbers))
            return false;
        double wScale=Numbers[0];

        if (!Simulate)
        {
            Chunks->Global->moov_trak_tkhd[Chunks->Global->moov_trak_FirstVideoIndex]->Matrix[0]=wScale;
            Chunks->Global->moov_trak_tkhd_Modified=true;
        }
        return true;
    }

    return false;
}

//---------------------------------------------------------------------------
bool mp4_Handler::Remove(const string &Field)
{
    //Integrity
    if (Chunks==NULL)
    {
        Errors<<"(No file name): Internal error"<<endl;
        PerFile_Error << "Internal error";
        return false;
    }

    if (Field=="com.universaladid.idregistry" || Field=="com.universaladid.idvalue")
    {
        if (!Chunks->Global->moov_meta_keys || !Chunks->Global->moov_meta_ilst)
            return true;

        auto& Keys=Chunks->Global->moov_meta_keys->Keys;
        auto& Items=Chunks->Global->moov_meta_ilst->Items;
        for (size_t Key_Pos=Keys.size(); Key_Pos; Key_Pos--)
            if (Keys[Key_Pos-1].Is(Field))
            {
                Keys.erase(Keys.begin()+Key_Pos-1);
                for (size_t Pos=Items.size(); Pos; Pos--)
                {
                    auto& Item=Items[Pos-1];
                    if (Item.name==Key_Pos)
                        Items.erase(Items.begin()+Pos-1);
                    else if (Item.name>Key_Pos)
                        Item.name--;
                }
                Chunks->Global->moov_meta_keys_Modified=true;
                Chunks->Global->moov_meta_ilst_Modified=true;
            }

        // Nothing else in the meta atom
        if (Keys.empty() && Chunks->Global->moov_meta_keys_Modified && Chunks->Global->moov_meta_IsRemovable)
        {
            delete Chunks->Global->moov_meta_hdlr;
            Chunks->Global->moov_meta_hdlr=NULL;
            Chunks->Global->moov_meta_hdlr_Modified=true;
            delete Chunks->Global->moov_meta_keys;
            Chunks->Global->moov_meta_keys=NULL;
            delete Chunks->Global->moov_meta_ilst;
            Chunks->Global->moov_meta_ilst=NULL;
        }

        return true;
    }
    else if (Field=="clef")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_tapt_clef.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_tapt_clef[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_tapt_clef.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_tapt_clef_Modified=true;
        }

        return true;
    }
    else if (Field=="prof")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_tapt_prof.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_tapt_prof[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_tapt_prof.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_tapt_prof_Modified=true;
        }

        return true;
    }
    else if (Field=="enof")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_tapt_enof.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_tapt_enof[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_tapt_enof.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_tapt_enof_Modified=true;
        }

        return true;
    }
    else if (Field=="fiel")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_fiel_Modified=true;
        }

        return true;
    }
    else if (Field=="colr")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_colr_Modified=true;
        }

        return true;
    }
    else if (Field=="gama")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_gama_Modified=true;
        }

        return true;
    }
    else if (Field=="pasp")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_pasp_Modified=true;
        }

        return true;
    }
    else if (Field=="mdcv")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_mdcv_Modified=true;
        }

        return true;
    }
    else if (Field=="clli")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clli_Modified=true;
        }

        return true;
    }
    else if (Field=="clap")
    {
        if (Chunks->Global->moov_trak_FirstVideoIndex!=(size_t)-1 && Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap.count(Chunks->Global->moov_trak_FirstVideoIndex))
        {
            delete Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap[Chunks->Global->moov_trak_FirstVideoIndex];
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap.erase(Chunks->Global->moov_trak_FirstVideoIndex);
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_clap_Modified=true;
        }

        return true;
    }
    else if (Field=="tmcd")
    {
        Chunks->Global->TimeCode_Track_Delete=true;
        return true;
    }
    else if (Field=="chan")
    {
        if (!Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.empty())
        {

            for(map<size_t, mp4_Base::global::block_moov_trak_mdia_minf_stbl_stsd_xxxx_chan*>::iterator It=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.begin();
                It!=Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.end(); It++)
                delete It->second;

            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan.clear();
            Chunks->Global->moov_trak_mdia_minf_stbl_stsd_xxxx_chan_Modified=true;
        }

        return true;
    }
    else if (Field=="wscale" || Field=="display_primaries" || Field=="luminance")
        return false;

    return Set(Field, string(), *block_strings_Get(Field), Chunk_Name2_Get(Field), Chunk_Name3_Get(Field));
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsModified(const string &Field)
{
    mp4_Base::global::block_strings** Chunk_Strings=block_strings_Get(Field);
    if (!Chunk_Strings || !*Chunk_Strings)
        return false;
    
    return IsModified(Field_Get(Field=="timereference (translated)"?string("timereference"):Field), *Chunk_Strings);
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsValid(const string &Field_, const string &Value_)
{
    if (!IsValid_Errors.str().empty())
    {
        Errors<<(Chunks?Chunks->Global->File_Name.To_Local():"")<<": "<<IsValid_Errors.str()<<endl;
        PerFile_Error << IsValid_Errors.str();
        return false;
    }
    else
        return true;
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsOriginal(const string &Field, const string &Value)
{
    mp4_Base::global::block_strings** Chunk_Strings=block_strings_Get(Field);
    if (!Chunk_Strings || !*Chunk_Strings)
        return true;
    
    return IsOriginal(Field_Get(Field=="timereference (translated)"?string("timereference"):Field), Value, *Chunk_Strings);
}

//---------------------------------------------------------------------------
string mp4_Handler::History(const string &Field)
{
    mp4_Base::global::block_strings** Chunk_Strings=block_strings_Get(Field);
    if (!Chunk_Strings || !*Chunk_Strings)
        return string();
    
    return History(Field_Get(Field), *Chunk_Strings);
}

//***************************************************************************
// Info
//***************************************************************************

//---------------------------------------------------------------------------
string mp4_Handler::Trace_Get()
{
    return Chunks->Global->Trace.str();
}

//---------------------------------------------------------------------------
string mp4_Handler::FileName_Get()
{
    return Chunks->Global->File_Name.To_Local();
}

//---------------------------------------------------------------------------
string mp4_Handler::FileDate_Get()
{
    return Chunks->Global->File_Date.To_Local();
}

//---------------------------------------------------------------------------
float mp4_Handler::Progress_Get()
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return 0;    
    CriticalSectionLocker(Chunks->Global->CS);
    if (Chunks->Global->Progress==1)
        return (float)0.99; //Must finish opening, see Open()
    return Chunks->Global->Progress;
}

//---------------------------------------------------------------------------
void mp4_Handler::Progress_Clear()
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return;

    CriticalSectionLocker(Chunks->Global->CS);
    Chunks->Global->Progress=0;
}

//---------------------------------------------------------------------------
bool mp4_Handler::Canceled_Get()
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return false;    
    CriticalSectionLocker(Chunks->Global->CS);
    return File_IsCanceled;
}

//---------------------------------------------------------------------------
void mp4_Handler::Cancel()
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return;    
    CriticalSectionLocker(Chunks->Global->CS);
    Chunks->Global->Canceling=true;
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsModified_Get()
{
    return true;
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsValid_Get()
{
    return File_IsValid;
}

//***************************************************************************
// Helpers - Per item
//***************************************************************************

//---------------------------------------------------------------------------
string mp4_Handler::Get(const string &Field, mp4_Base::global::block_strings* &Chunk_Strings)
{
    if (!File_IsValid)
        return string();

    return mp4_Handler_EmptyZtring_Const;
}

//---------------------------------------------------------------------------
bool mp4_Handler::Set(const string &Field, const string &Value, mp4_Base::global::block_strings* &Chunk_Strings, int32u Chunk_Name2, int32u Chunk_Name3)
{
    if (!File_IsValid
     || &Chunk_Strings==NULL) 
        return false;
    
    if ((Chunk_Strings!=NULL && Value==Chunk_Strings->Strings[Field])
     || (Chunk_Strings==NULL && Value.empty()))
        return true; //Nothing to do

    //Overwrite_Reject
    if (Overwrite_Reject && Chunk_Strings!=NULL && !Chunk_Strings->Strings[Field].empty())
    {
        Errors<<(Chunks?Chunks->Global->File_Name.To_Local():"")<<": overwriting is not authorized ("<<Field<<")"<<endl;
        PerFile_Error << "Overwriting is not authorized (" << Field << ")";
        return false;
    }

    //Filling
    bool Alreadyexists=false;
    for (size_t Pos=0; Pos<Chunk_Strings->Histories[Field].size(); Pos++)
        if (Chunk_Strings->Histories[Field][Pos]==Chunk_Strings->Strings[Field])
            Alreadyexists=true;
    if (!Alreadyexists)
        Chunk_Strings->Histories[Field].push_back(Chunk_Strings->Strings[Field]);
    Chunk_Strings->Strings[Field]=Value;

    return true;
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsOriginal(const string &Field, const string &Value, mp4_Base::global::block_strings* &Chunk_Strings)
{
    if (!File_IsValid || &Chunk_Strings==NULL || Chunk_Strings==NULL)
        return Value.empty();
   
    if (Chunk_Strings->Histories[Field].empty())
        return Value==Chunk_Strings->Strings[Field];
   
    return Value==Chunk_Strings->Histories[Field][0];
}

//---------------------------------------------------------------------------
bool mp4_Handler::IsModified(const string &Field, mp4_Base::global::block_strings* &Chunk_Strings)
{
    if (!File_IsValid)
        return false;

    if (&Chunk_Strings!=NULL && Chunk_Strings && Chunk_Strings->Histories.find(Field)!=Chunk_Strings->Histories.end())
    {
        return !Chunk_Strings->Histories[Field].empty() && Chunk_Strings->Histories[Field][0]!=Chunk_Strings->Strings[Field];
    }
    else
        return false;
}

//---------------------------------------------------------------------------
string mp4_Handler::History(const string &Field, mp4_Base::global::block_strings* &Chunk_Strings)
{
    if (!File_IsValid)
        return string();

    return mp4_Handler_EmptyZtring_Const;
}

//***************************************************************************
// Configuration
//***************************************************************************

//---------------------------------------------------------------------------
void mp4_Handler::Options_Update()
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return;

    Chunks->Global->NewChunksAtTheEnd=NewChunksAtTheEnd;
}

//***************************************************************************
// Helpers - Retrieval of blocks info
//***************************************************************************

//---------------------------------------------------------------------------
mp4_Base::global::block_strings** mp4_Handler::block_strings_Get(const string &Field)
{
    if (Chunks==NULL || Chunks->Global==NULL)
        return NULL;    

    //INFO
    //if (Field.size()==4)
    //    return &Chunks->Global->INFO;
    
    //Unknown
    return NULL;
}

//---------------------------------------------------------------------------
string mp4_Handler::Field_Get(const string &Field)
{
    //Unknown
    return 0x00000000;
}

//---------------------------------------------------------------------------
int32u mp4_Handler::Chunk_Name2_Get(const string &Field)
{  
    //Unknown
    return 0x00000000;
}

//---------------------------------------------------------------------------
int32u mp4_Handler::Chunk_Name3_Get(const string &Field)
{
    //Unknown / not needed
    return 0x00000000;
}
