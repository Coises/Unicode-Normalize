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

#include "Framework/PluginFramework.h"
using namespace NPP;


// Routines that process menu commands

void normalizeC();
void normalizeD();
void normalizeKC();
void normalizeKD();
void showAllNormalizationForms();
void showAboutDialog();


// Name and define any shortcut keys to be assigned as menu item defaults: Ctrl, Alt, Shift and the virtual key code
//
// Define menu commands:
//     text to appear on menu (ignored for a menu separator line)
//     address of a void, zero-argument function that processes the command (0 for a menu separator line)
//         recommended: use plugin.cmd, per examples, to wrap the function, setting Scintilla pointers and bypassing notifications
//     ignored on call; on return, Notepad++ will fill this in with the menu command ID it assigns
//     whether to show a checkmark beside this item on initial display of the menu
//     0 or default shortcut key (menu accelerator) specified as the address of an NPP::ShortcutKey structure

FuncItem menuDefinition[] = {
    { L"NFC (canonical composition)"       , []() {plugin.cmd(normalizeC               );}, 0, false, 0},
    { L"NFD (canonical decomposition)"     , []() {plugin.cmd(normalizeD               );}, 0, false, 0},
    { L"NFKC (compatibility composition)"  , []() {plugin.cmd(normalizeKC              );}, 0, false, 0},
    { L"NFKD (compatibility decomposition)", []() {plugin.cmd(normalizeKD              );}, 0, false, 0},
    { 0                                    , 0                                            , 0, false, 0},
    { L"Show All Normalization Forms"      , []() {plugin.cmd(showAllNormalizationForms);}, 0, false, 0},
    { 0                                    , 0                                            , 0, false, 0},
    { L"About..."                          , []() {plugin.cmd(showAboutDialog          );}, 0, false, 0}
};


// Tell Notepad++ the plugin name

extern "C" __declspec(dllexport) const wchar_t* getName() {
    return L"Unicode Normalize";
}


// Tell Notepad++ about the plugin menu

extern "C" __declspec(dllexport) FuncItem * getFuncsArray(int *n) {
//    loadConfiguration();
    *n = sizeof(menuDefinition) / sizeof(FuncItem);
    return reinterpret_cast<FuncItem*>(&menuDefinition);
}


// Notification processing: each notification desired must be sent to a function that will handle it.

extern "C" __declspec(dllexport) void beNotified(SCNotification*) {}


// This is rarely used, but a few Notepad++ commands call this routine as part of their processing

extern "C" __declspec(dllexport) LRESULT messageProc(UINT, WPARAM, LPARAM) {return TRUE;}
