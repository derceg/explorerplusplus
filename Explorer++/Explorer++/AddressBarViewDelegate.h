// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "../Helper/Pidl.h"
#include <string>
#include <vector>

struct AddressBarDropDownItem
{
	PidlAbsolute pidl;
	std::wstring text;
	int iconIndex;
};

// Allows the AddressBarView controller to be notified of events that occur within the view.
class AddressBarViewDelegate
{
public:
	virtual ~AddressBarViewDelegate() = default;

	virtual bool OnKeyPressed(UINT key) = 0;
	virtual void OnBeginDrag() = 0;
	virtual void OnFocused() = 0;
	virtual std::vector<AddressBarDropDownItem> GetDropDownItems() const = 0;
	virtual void OnDropDownItemSelected(const PidlAbsolute &pidl) = 0;
};
