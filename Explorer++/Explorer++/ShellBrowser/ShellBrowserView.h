// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ViewBase.h"

class ShellBrowserView : public ViewBase
{
public:
	ShellBrowserView(ViewBase *parent);

private:
	static HWND CreateListView(ViewBase *parent);
};
