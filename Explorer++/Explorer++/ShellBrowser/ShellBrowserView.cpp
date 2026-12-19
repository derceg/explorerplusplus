// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellBrowser/ShellBrowserView.h"
#include "../Helper/Controls.h"

ShellBrowserView::ShellBrowserView(ViewBase *parent) : ViewBase(CreateListView(parent), parent)
{
}

HWND ShellBrowserView::CreateListView(ViewBase *parent)
{
	// Note that the only reason LVS_REPORT is specified here is so that the listview header theme
	// can be set immediately when in dark mode. Without this style, ListView_GetHeader() will
	// return NULL. The actual view mode set here doesn't matter, since it will be updated when
	// navigating to a folder.
	HWND hwnd = ::CreateListView(parent->GetHWND(),
		WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | LVS_REPORT | LVS_EDITLABELS
			| LVS_SHOWSELALWAYS | LVS_SHAREIMAGELISTS | LVS_AUTOARRANGE | WS_TABSTOP
			| LVS_ALIGNTOP);
	CHECK(hwnd);
	return hwnd;
}
