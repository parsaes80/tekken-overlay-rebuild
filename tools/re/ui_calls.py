#!/usr/bin/env python3
"""Summarise a decompiled view function as its sequence of ImGui calls, with the ImGui 1.90.1
functions identified in the original DLL renamed (see docs/ui.md for the full table).
   python3 -I tools/re/ui_calls.py docs/decompiled/0x18006c8f0.c"""
import re, sys
names = {'1800cee10': 'Text', '1800cee00': 'TextUnformatted', '1800d0760': 'Checkbox', '1800c6050': 'SameLine',
         '1800b1720': 'IsItemHovered', '1800c6490': 'BeginTooltip', '1800c4070': 'GetFontSize',
         '1800c3ef0': 'PushTextWrapPos', '1800c3f40': 'PopTextWrapPos', '1800bfaa0': 'EndTooltip', '1800c66d0': 'EndTooltip',
         '1800a8490': 'SetNextItemWidth', '1800a8940': 'GetStyle', '1800a8e40': 'PushStyleVar(float)',
         '1800a90b0': 'PushStyleVar(ImVec2)', '1800a9150': 'PopStyleVar', '1800c3d80': 'PushItemFlag', '1800c3e00': 'PopItemFlag',
         '1800e5f20': 'InputTextMultiline', '1800a9b60': 'CalcTextSize', '1800d0fb0': 'Dummy', '1800c6330': 'BeginGroup',
         '1800c5d70': 'EndGroup', '1800c62b0': 'GetFrameHeight', '1800c1120': 'GetContentRegionAvail',
         '1800c6180': 'PushItemWidth', '1800c61e0': 'PopItemWidth', '1800da360': 'InputInt', '1800da2d0': 'InputFloat',
         '1800cfa40': 'Button', '1800c4820': 'PushID', '1800c4a00': 'PopID', '1800d1300': 'BeginCombo',
         '1800d1bf0': 'Selectable', '1800c6e10': 'EndCombo', '1800e02d0': 'ColorEdit4', '1800b9f80': 'Begin',
         '1800b1e20': 'GetMainViewport', '1800b1cd0': 'GetForegroundDrawList', '18008b170': 'ImDrawList::AddText',
         '1800a1740': 'ImFont::CalcTextSizeA', '1800c4040': 'GetWindowDrawList',
         '180058480': 'BeginGroupPanel', '180058810': 'EndGroupPanel', '18006ee10': 'ModBaseView::Draw',
         '180079770': 'DropDownMenu::Draw', '18007d3f0': 'signal.emit', '18007d0c0': 'signal.connect'}
for line in open(sys.argv[1]):
    s = line.strip()
    calls = re.findall(r'FUN_([0-9a-f]{9})', s)
    if not calls and '"' not in s:
        continue
    for c in calls:
        s = s.replace('FUN_' + c, names.get(c, 'FUN_' + c))
    print('   ', s.replace('thunk_EndTooltip', 'EndTooltip')[:170])
