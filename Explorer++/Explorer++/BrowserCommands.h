// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TabStorage.h"
#include <vector>

class Browser;
class BrowserFactory;

namespace BrowserCommands
{

void NewWindow(Browser *browser, BrowserFactory *browserFactory,
	const std::vector<TabStorageData> &tabs = {});

}
