// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellTreeViewV2.h"

ShellTreeViewV2::ShellTreeViewV2(ViewBase *parent, const KeyboardState *keyboardState,
	LabelEditHandlerFactory labelEditHandlerFactory) :
	TreeView(CreateTreeViewWindow(parent), keyboardState, std::move(labelEditHandlerFactory))
{
	SetupSmallShellImageList();
}

HWND ShellTreeViewV2::CreateTreeViewWindow(ViewBase *parent)
{
	HWND hwnd = CreateWindow(WC_TREEVIEW, L"",
		WS_CHILD | WS_TABSTOP | TVS_SHOWSELALWAYS | TVS_HASBUTTONS | TVS_EDITLABELS | TVS_HASLINES
			| TVS_TRACKSELECT,
		0, 0, 0, 0, parent->GetHWND(), nullptr, GetModuleHandle(nullptr), nullptr);
	CHECK(hwnd);
	return hwnd;
}
