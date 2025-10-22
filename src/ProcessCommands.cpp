// This file is part of Unicode Normalize.
// Copyright 2025 by rjf.

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// at your option any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include "CommonData.h"


namespace utf8byte {
    bool isASCII(char c) { return (c & 0x80) == 0x00; }
    bool isTrail(char c) { return (c & 0xC0) == 0x80; }
    bool isLead2(char c) { return (c & 0xE0) == 0xC0 && (c & 0xFE) != 0xC0; }
    bool isLead3(char c) { return (c & 0xF0) == 0xE0; }
    bool isLead4(char c) { return (c & 0xFC) == 0xF0 || c == 0xF4; }
    bool isTrash(char c) { return (c & 0xFE) == 0xC0 || ((c & 0xF0) == 0xF0 && (c & 0x0C) != 0x00 && c != 0xF4); }
    bool badPair(unsigned char c1, unsigned char c2) {
        // checks first two of 3 or 4 byte sequences; does not validate 1 or 2 byte sequences
        return ((c1 == 0xE0 && c2 < 0xA0) || (c1 == 0xED && c2 > 0x9F) || (c1 == 0xF0 && c2 < 0x90) || (c1 == 0xF4 && c2 > 0x8F));
    }
    size_t implicit_length(char c) {
        return isASCII(c) ? 1
            : isLead2(c) ? 2
            : isLead3(c) ? 3
            : isLead4(c) ? 4
            : 0;
    }
    bool valid_trail(char c1, char c2, char c3) { return !badPair(c1, c2) && isTrail(c2) && isTrail(c3); }
    bool valid_trail(char c1, char c2, char c3, char c4) { return !badPair(c1, c2) && isTrail(c2) && isTrail(c3) && isTrail(c4); }
    char32_t to32(char c1, char c2) { return (((c1 & 0x1F) << 6) | (c2 & 0x3F)); }
    char32_t to32(char c1, char c2, char c3) { return (((c1 & 0x0F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F)); }
    char32_t to32(char c1, char c2, char c3, char c4) { return (((c1 & 0x07) << 18) | ((c2 & 0x3F) << 12) | ((c3 & 0x3F) << 6) | (c4 & 0x3F)); }
}


std::string charsToUTF32(const std::string s) {
    using namespace utf8byte;
    if (s.empty()) return "";
    std::string r;
    for (size_t p = 0; p < s.length();) {
        size_t len = implicit_length(s[p]);
        if (p + len > s.length()) {
            r += " ------";
            break;
        }
        char32_t v = 0xFFFFFFFF;
        switch (len) {
        case 1:
            v = s[p];
            break;
        case 2:
            if (!isTrail(s[p + 1])) break;
            v = to32(s[p], s[p + 1]);
            break;
        case 3:
            if (!valid_trail(s[p], s[p + 1], s[p + 2])) break;
            v = to32(s[p], s[p + 1], s[p + 2]);
            break;
        case 4:
            if (!valid_trail(s[p], s[p + 1], s[p + 2], s[p + 3])) break;
            v = to32(s[p], s[p + 1], s[p + 2], s[p + 3]);
            break;
        default:;
            len = 1;
        }
        p += len;
        if (v >= 0x110000) {
            r += " ------";
            continue;
        }
        char result[6];
        auto tcr = std::to_chars(result, result + 6, v, 16);
        size_t resultLength = tcr.ptr - result;
        r += std::string(" 000000").substr(0, 7 - resultLength) + std::string(result, resultLength);
    }
    return r.substr(1);
}


bool normalize(NORM_FORM nf, const std::string& source, std::string& target) {

    if (source.empty()) {
        target = "";
        return true;
    }

    const std::wstring text = toWide(source, CP_UTF8);
    const int sl = static_cast<int>(text.length());
    const int tl = 2 * NormalizeString(nf, text.data(), sl, 0, 0);

    if (tl <= 0) {
        target = "Normalization failed with an error in NormalizeString:\nThe estimated result length was zero.";
        return false;
    }

    std::wstring norm(tl, 0);
    const int nl = NormalizeString(nf, text.data(), sl, norm.data(), tl);

    if (nl <= 0) {
        auto err = GetLastError();
        target = "Normalization failed with an error in NormalizeString:\n";
        switch (err) {
        case ERROR_INSUFFICIENT_BUFFER:
            target += "A supplied buffer size was not large enough, or it was incorrectly set to NULL.";
            break;
        case ERROR_INVALID_PARAMETER:
            target += "A parameter value was invalid.";
            break;
        case ERROR_NO_UNICODE_TRANSLATION:
            target += "Invalid Unicode was present in a string to be normalized at index " + std::to_string(-nl) + ".";
            break;
        default:
            target += "The reason is not known.";
        }
        return false;
    }

    norm.resize(nl);
    target = fromWide(norm, CP_UTF8);
    return true;
}


void normalize(NORM_FORM nf) {

    if (npp(NPPM_GETBUFFERENCODING, npp(NPPM_GETCURRENTBUFFERID, 0, 0), 0) < 1) {
        MessageBoxW(plugin.nppData._nppHandle, L"Normalization of text in ANSI files is not possible.",
            L"Unicode Normalize", MB_ICONERROR);
        return;
    }

    const int n = sci.Selections();
    const bool wholeFile = n == 1 && sci.SelectionEmpty();

    for (int i = 0; i < n; ++i) {
        if ((wholeFile ? sci.Length() : sci.SelectionNEnd(i) - sci.SelectionNStart(i)) <= std::numeric_limits<int>::max()) continue;
        MessageBoxW(plugin.nppData._nppHandle,
            (L"This plugin cannot normalize selections larger than "
                + std::to_wstring(std::numeric_limits<int>::max()) + L" bytes.").data(),
            L"Unicode Normalize", MB_ICONERROR);
        return;
    }

    sci.BeginUndoAction();

    for (int i = 0; i < n; ++i) {
        const Scintilla::Position left  = wholeFile ? 0 : sci.SelectionNStart(i);
        const Scintilla::Position right = wholeFile ? sci.Length() : sci.SelectionNEnd(i);
        if (left == right) continue;
        sci.SetTargetRange(left, right);
        std::string norm;
        if (normalize(nf, sci.TargetText(), norm)) sci.ReplaceTarget(norm);
        else {
            MessageBoxW(plugin.nppData._nppHandle, toWide(norm).data(), L"Unicode Normalize", MB_ICONERROR);
            return;
        }
    }

    sci.EndUndoAction();
}


void normalizeC () { normalize(NormalizationC ); }
void normalizeD () { normalize(NormalizationD ); }
void normalizeKC() { normalize(NormalizationKC); }
void normalizeKD() { normalize(NormalizationKD); }


void showAllNormalizationForms() {

    if (sci.Length() == 0) return;
    if (sci.Selections() > 1) {
        MessageBoxW(plugin.nppData._nppHandle, L"Show All Normalization Forms does not work on multiple or column selections.",
                                               L"Unicode Normalize", MB_ICONERROR);
        return;
    }

    const bool                 whole  = sci.SelectionEmpty();
    const Scintilla::Position  right  = whole ? sci.Length() : sci.SelectionEnd();
    const Scintilla::EndOfLine eolm   = sci.EOLMode();
    const std::string          eol    = eolm == Scintilla::EndOfLine::Cr ? "\r" : eolm == Scintilla::EndOfLine::Lf ? "\n" : "\r\n";

    std::string source = whole ? sci.GetText(sci.Length()) : sci.GetSelText();
    bool atLeft = false;
    if (source.back() == '\n') { atLeft = true; source.pop_back(); }
    if (source.empty()) return;
    if (source.back() == '\r') { atLeft = true; source.pop_back(); }
    if (source.empty()) return;

    std::string block1, block2, block3, block4, msg;

    if (normalize(NormalizationC, source, block1)) {
        if (normalize(NormalizationD, source, block2)) {
            if (normalize(NormalizationKC, source, block3)) {
                if (normalize(NormalizationKD, source, block4)) {
                    std::string chars1 = charsToUTF32(block1);
                    std::string chars2 = charsToUTF32(block2);
                    std::string chars3 = charsToUTF32(block3);
                    std::string chars4 = charsToUTF32(block4);
                    if (chars1.length() < 60 && chars2.length() < 60 && chars3.length() < 60 && chars4.length() < 60) {
                        block1 = block1 + "  " + chars1;
                        block2 = block2 + "  " + chars2;
                        block3 = block3 + "  " + chars3;
                        block4 = block4 + "  " + chars4;
                    }
                    std::string composite = (atLeft ? eol : eol + eol)
                                          + block1 + eol + eol + block2 + eol + eol + block3 + eol + eol + block4
                                          + (atLeft ? eol + eol : eol);
                    Scintilla::Position insert = atLeft ? right : sci.LineEnd(sci.LineFromPosition(right));
                    sci.SetTargetRange(insert, insert); sci.ReplaceTarget(composite);
                    return;
                }
                else msg = block4;
            }
            else msg = block3;
        }
        else msg = block2;
    }
    else msg = block1;

    MessageBoxW(plugin.nppData._nppHandle, toWide(msg).data(), L"Unicode Normalize", MB_ICONERROR);
    return;

}