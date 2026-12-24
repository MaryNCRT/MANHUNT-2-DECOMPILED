// Putting 16-bit text into an overlay: splitting it into lines and starting its display.
// Also the append function of the game's string class String_t.
#include "mh2/types.h"
#include "mh2/crt.h"
#include "mh2/classes/CPlayer.h"
#include "mh2/classes/CTextOverlay.h"
#include "mh2/classes/String_t.h"

// Text is stored as 16-bit characters.
typedef uint16_t wchar16;

enum {
    kMaxLines = 10,
    kMaxWideChars = 512,
    kLayoutFailed = 0xFFFF,  // from AddWord: a word is too wide even when hyphenated
    kSoundMessage = 7,
};

extern "C" {
// @abi 0x0058A530 eax(ecx,s0,s1)
int32_t CTextOverlay_AddWord_0058A530(CTextOverlay* self, wchar16* word, int32_t line);
// @abi 0x0058A790 void(ecx)
void CTextOverlay_JustifyLines_0058A790(CTextOverlay* self);
// @abi 0x0058A4A0 eax(ecx,s0)
int32_t CTextOverlay_Start_0058A4A0(CTextOverlay* self, int32_t displayTimeMs);
// @abi 0x00589FA0 eax(s0)
int32_t IsNoTextMarker_00589FA0(const wchar16* text);
// @abi 0x0056BA80 void(s0,s1,s2)
void WideStrNCpy_0056BA80(wchar16* out, const wchar16* text, int32_t count);
// @abi 0x004C5540 void(s0,s1)
void cDMAudio_PlayFrontEndSound_004C5540(int32_t sound, float volume);
// @abi 0x005FDE20 eax(ecx,s0)
void* String_t_String_t_005FDE20(String_t* self, const String_t* other);
// @abi 0x005FDB40 void(ecx)
void String_t_Dtor_005FDB40(String_t* self);
// @abi 0x005FDC90 void(ecx,s0)
void String_t_Allocate_005FDC90(String_t* self, int32_t length);

extern CTextOverlay g_SystemOverlay_006C6BB8;  // controller, disc and save messages
extern CPlayer* g_Player_00789490;
extern char g_EmptyString_00797F4C[];  // what a String_t without a buffer points at; [0] is the terminator
}

// Splits the text into words and lays them out over the overlay's lines. A word keeps the
// spaces that follow it (the first one also those before it). False if there is no text or
// a word is too wide to be hyphenated (not checked for the last word). Words are not checked
// against the size of the buffer.
// @fn 0x0058AB80 eax(ecx,s0)
extern "C" int32_t CTextOverlay_LayoutTextWide_0058AB80(CTextOverlay* self, const wchar16* text)
{
    if (text == nullptr || *text == 0) {
        return 0;
    }
    for (int32_t i = 0; i < kMaxLines; i++) {
        self->lines[i * kMaxWideChars] = 0;
    }

    wchar16 word[kMaxWideChars];
    int32_t line = 0;
    int32_t pos = 0;
    int32_t length = 0;
    while (text[pos] == ' ') {
        word[length++] = text[pos++];
    }
    do {
        if (text[pos] != ' ' && text[pos] != 0) {
            word[length++] = text[pos++];
            continue;
        }
        while (text[pos] == ' ') {
            word[length++] = text[pos++];
        }
        word[length] = 0;
        length = 0;
        line = CTextOverlay_AddWord_0058A530(self, word, line);
        if (line == kLayoutFailed) {
            return 0;
        }
    } while (text[pos] != 0);

    // The last word; empty when the text ended in spaces.
    word[length] = 0;
    self->lastLine = (uint32_t)CTextOverlay_AddWord_0058A530(self, word, line);
    if (self->justify != 0) {
        CTextOverlay_JustifyLines_0058A790(self);
    }
    return 1;
}

// Shows a text, with the message sound if asked for. Does nothing for the "no text" marker, or
// while the player is dead (the system overlay still works then). False if nothing is shown.
// @fn 0x0058B2B0 eax(ecx,s0,s1,s2)
extern "C" int32_t CTextOverlay_SetText_0058B2B0(CTextOverlay* self, const wchar16* text, int32_t playSound, int32_t displayTimeMs)
{
    if (IsNoTextMarker_00589FA0(text) != 0) {
        return 0;
    }
    if (self != &g_SystemOverlay_006C6BB8 && g_Player_00789490 != nullptr && g_Player_00789490->health <= 0.0f) {
        return 0;
    }

    int32_t fits = CTextOverlay_LayoutTextWide_0058AB80(self, text);
    self->narrowText = nullptr;
    if (fits == 0) {
        self->wideText = nullptr;
        return 0;
    }
    self->wideText = self->text;
    WideStrNCpy_0056BA80((wchar16*)self->text, text, kMaxWideChars);
    ((wchar16*)self->wideText)[kMaxWideChars - 1] = 0;
    if (playSound != 0) {
        cDMAudio_PlayFrontEndSound_004C5540(kSoundMessage, -1.0f);
    }
    return CTextOverlay_Start_0058A4A0(self, displayTimeMs);
}

// Adds `length` characters to the end, moving to a bigger buffer if they do not fit.
// @fn 0x005FDF40 void(ecx,s0,s1)
extern "C" void String_t_Append_005FDF40(String_t* self, int32_t length, const char* text)
{
    if (length == 0) {
        return;
    }
    int32_t total = self->length + length;
    if (total > self->capacity) {
        if (total == 0) {
            return;
        }
        String_t old;
        String_t_String_t_005FDE20(&old, self);
        String_t_Dtor_005FDB40(self);
        String_t_Allocate_005FDC90(self, total);  // also writes the terminator
        int32_t oldLength = old.length;
        memcpy(self->text, old.text, (uint32_t)oldLength);
        memcpy(self->text + oldLength, text, (uint32_t)length);
        self->length = (int16_t)(oldLength + length);
        String_t_Dtor_005FDB40(&old);
    } else {
        memcpy(self->text + self->length, text, (uint32_t)length);
        self->length = (int16_t)(self->length + length);
        self->text[self->length] = g_EmptyString_00797F4C[0];
    }
}
