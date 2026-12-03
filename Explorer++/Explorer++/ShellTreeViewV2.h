// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TreeView.h"

class ShellTreeViewV2 : public TreeView
{
public:
	ShellTreeViewV2(ViewBase *parent, const KeyboardState *keyboardState,
		LabelEditHandlerFactory labelEditHandlerFactory);

private:
	static HWND CreateTreeViewWindow(ViewBase *parent);
};
