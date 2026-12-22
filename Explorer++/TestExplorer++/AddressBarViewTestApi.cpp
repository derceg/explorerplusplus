// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "AddressBarViewTestApi.h"
#include "AddressBarView.h"

AddressBarViewTestApi::AddressBarViewTestApi(AddressBarView *view) : m_view(view)
{
}

AddressBarViewDelegate *AddressBarViewTestApi::GetDelegate()
{
	return m_view->m_delegate;
}

void AddressBarViewTestApi::SimulateDropDown(std::optional<DropDownSelection> selection)
{
	SendMessage(m_view->GetHWND(), CB_SHOWDROPDOWN, true, 0);

	if (selection)
	{
		CHECK(selection->index >= 0);
		auto selectedIndex = SendMessage(m_view->GetHWND(), CB_SETCURSEL, selection->index, 0);
		CHECK_EQ(selectedIndex, selection->index);

		if (selection->accepted)
		{
			m_view->OnDropDownItemSelected(m_view->m_weakPtrFactory.GetWeakPtr());
		}
	}

	SendMessage(m_view->GetHWND(), CB_SHOWDROPDOWN, false, 0);
}
