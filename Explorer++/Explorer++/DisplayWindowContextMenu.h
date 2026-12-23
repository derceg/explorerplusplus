// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "MenuBase.h"

class Browser;
struct Config;
class ResourceLoader;

class DisplayWindowContextMenu : public MenuBase
{
public:
	DisplayWindowContextMenu(MenuView *menuView, const AcceleratorManager *acceleratorManager,
		Browser *browser, Config *config, const ResourceLoader *resourceLoader);

private:
	void BuildMenu(const ResourceLoader *resourceLoader);
	void OnChangeColors();

	Browser *const m_browser;
	Config *const m_config;
};
