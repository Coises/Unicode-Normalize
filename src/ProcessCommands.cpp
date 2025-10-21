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

void normalize(NORM_FORM nf) {
    if (npp(NPPM_GETBUFFERENCODING, npp(NPPM_GETCURRENTBUFFERID, 0, 0), 0) < 1) {
        MessageBoxW(plugin.nppData._nppHandle, L"Normalization of text in ANSI files is not possible.",
            L"Unicode Normalize", MB_ICONERROR);
        return;
    }
    const int n = sci.Selections();
    const bool wholeFile = n == 1 && sci.SelectionEmpty();
    for (int i = 0; i < n; ++i) {
        if ( (wholeFile ? sci.Length() : sci.SelectionNEnd(i) - sci.SelectionNStart(i)) <= std::numeric_limits<int>::max()) continue;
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
        const std::wstring text = toWide(sci.TargetText(), CP_UTF8);
        const int sl = static_cast<int>(text.length());
        const int tl = 2 * NormalizeString(nf, text.data(), sl, 0, 0);
        if (tl <= 0) continue;
        std::wstring norm(tl, 0);
        const int nl = NormalizeString(nf, text.data(), sl, norm.data(), tl);
        if (nl <= 0) {
            auto err = GetLastError();
            std::wstring msg = L"Normalization failed with an error in NormalizeString:\n";
            switch (err) {
            case ERROR_INSUFFICIENT_BUFFER:
                msg += L"A supplied buffer size was not large enough, or it was incorrectly set to NULL.";
                break;
            case ERROR_INVALID_PARAMETER:
                msg += L"A parameter value was invalid.";
                break;
            case ERROR_NO_UNICODE_TRANSLATION:
                msg += L"Invalid Unicode was present in a string to be normalized at index " + std::to_wstring(-nl) + L".";
                break;
            default:
                msg += L"The reason is not known.";
            }
            if (!wholeFile) sci.SetSel(left, right);
            sci.EndUndoAction();
            MessageBoxW(plugin.nppData._nppHandle, msg.data(), L"Unicode Normalize", MB_ICONERROR);
            return;
        }
        norm.resize(nl);
        sci.ReplaceTarget(fromWide(norm, CP_UTF8));
    }
    sci.EndUndoAction();
}

void normalizeC () { normalize(NormalizationC ); }
void normalizeD () { normalize(NormalizationD ); }
void normalizeKC() { normalize(NormalizationKC); }
void normalizeKD() { normalize(NormalizationKD); }
