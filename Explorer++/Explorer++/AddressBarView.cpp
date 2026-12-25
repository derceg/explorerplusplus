// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "AddressBarView.h"
#include "AddressBarViewDelegate.h"
#include "Runtime.h"
#include "../Helper/DpiCompatibility.h"
#include "../Helper/WindowHelper.h"
#include "../Helper/WindowSubclass.h"
#include <boost/algorithm/string/predicate.hpp>
#include <Shlwapi.h>

AddressBarView::AddressBarView(ViewBase *parent, const Runtime *runtime, const Config *config) :
	ViewBase(CreateAddressBar(parent), parent),
	m_runtime(runtime),
	m_fontSetter(GetHWND(), config)
{
	HIMAGELIST smallIcons;
	BOOL res = Shell_GetImageLists(nullptr, &smallIcons);
	CHECK(res);
	SendMessage(GetHWND(), CBEM_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(smallIcons));

	AddSubclass(std::make_unique<WindowSubclass>(GetHWND(),
		std::bind_front(&AddressBarView::ComboBoxExSubclass, this)));

	auto edit = GetEditControl();
	AddSubclass(std::make_unique<WindowSubclass>(edit,
		std::bind_front(&AddressBarView::EditSubclass, this)));

	HRESULT hr = SHAutoComplete(edit, SHACF_FILESYSTEM | SHACF_AUTOSUGGEST_FORCE_ON);
	DCHECK(SUCCEEDED(hr));

	AddSubclass(std::make_unique<WindowSubclass>(parent->GetHWND(),
		std::bind_front(&AddressBarView::ParentSubclass, this)));

	m_fontSetter.fontUpdatedSignal.AddObserver(
		std::bind(&AddressBarView::OnFontOrDpiUpdated, this));
}

AddressBarView::~AddressBarView() = default;

HWND AddressBarView::CreateAddressBar(ViewBase *parent)
{
	// Note that a non 0 height needs to be passed in here. That's because the control will
	// interpret the height as the combined height of the edit control plus dropdown (see
	// https://devblogs.microsoft.com/oldnewthing/20060310-17/?p=31973).
	//
	// If the height is 0, the edit control will still display normally, but the dropdown will
	// seemingly never appear, since its height will be 0.
	return CreateWindowEx(WS_EX_TOOLWINDOW, WC_COMBOBOXEX, L"",
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_CLIPSIBLINGS
			| WS_CLIPCHILDREN,
		0, 0, 0, 200, parent->GetHWND(), nullptr, GetModuleHandle(nullptr), nullptr);
}

LRESULT AddressBarView::ComboBoxExSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DPICHANGED_AFTERPARENT:
		OnFontOrDpiUpdated();
		break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT AddressBarView::EditSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_KEYDOWN:
		if (OnKeyPressed(static_cast<UINT>(wParam)))
		{
			return 0;
		}
		break;

	case WM_SETFOCUS:
		if (m_delegate)
		{
			m_delegate->OnFocused();
		}
		break;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

LRESULT AddressBarView::ParentSubclass(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
	case WM_COMMAND:
		if (reinterpret_cast<HWND>(lParam) == GetHWND())
		{
			switch (HIWORD(wParam))
			{
			case CBN_DROPDOWN:
				OnDropDownShown();
				break;

			case CBN_SELENDOK:
				OnDropDownItemSelected(m_weakPtrFactory.GetWeakPtr());
				break;

			case CBN_CLOSEUP:
				OnDropDownClosed();
				break;
			}
		}
		break;

	case WM_NOTIFY:
		if (reinterpret_cast<LPNMHDR>(lParam)->hwndFrom == GetHWND())
		{
			switch (reinterpret_cast<LPNMHDR>(lParam)->code)
			{
			case CBEN_DRAGBEGIN:
				if (m_delegate)
				{
					m_delegate->OnBeginDrag();
				}
				break;
			}
		}
		break;
	}

	return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

void AddressBarView::SetDelegate(AddressBarViewDelegate *delegate)
{
	m_delegate = delegate;
}

HWND AddressBarView::GetHWND() const
{
	return ViewBase::GetHWND();
}

int AddressBarView::GetHeight() const
{
	RECT rect;
	auto res = GetWindowRect(GetHWND(), &rect);
	CHECK(res);

	return GetRectHeight(&rect);
}

std::wstring AddressBarView::GetText() const
{
	return GetWindowString(GetHWND());
}

bool AddressBarView::IsTextModified() const
{
	return SendMessage(GetEditControl(), EM_GETMODIFY, 0, 0);
}

void AddressBarView::SelectAllText()
{
	SendMessage(GetEditControl(), EM_SETSEL, 0, -1);
}

AddressBarView::TextSelection AddressBarView::GetSelection() const
{
	TextSelection selection;
	SendMessage(GetEditControl(), EM_GETSEL, reinterpret_cast<WPARAM>(&selection.start),
		reinterpret_cast<LPARAM>(&selection.end));
	return selection;
}

void AddressBarView::SetSelection(const TextSelection &selection)
{
	SendMessage(GetEditControl(), EM_SETSEL, selection.start, selection.end);
}

void AddressBarView::SetPermanentTextAndIcon(const std::wstring &text, int iconIndex)
{
	m_permanentContents = { text, iconIndex };

	if (IsTextModified())
	{
		return;
	}

	SetDisplayedDetails(text, iconIndex);
}

void AddressBarView::SetPermanentIcon(int iconIndex)
{
	CHECK(m_permanentContents);
	m_permanentContents->iconIndex = iconIndex;

	if (IsTextModified())
	{
		return;
	}

	SetDisplayedDetails(std::nullopt, iconIndex);
}

void AddressBarView::SetDisplayedDetails(const std::optional<std::wstring> &text, int iconIndex)
{
	COMBOBOXEXITEM comboBoxItem = {};
	comboBoxItem.mask = CBEIF_IMAGE | CBEIF_SELECTEDIMAGE;
	comboBoxItem.iItem = -1;
	comboBoxItem.iImage = iconIndex;
	comboBoxItem.iSelectedImage = iconIndex;

	if (text)
	{
		WI_SetFlag(comboBoxItem.mask, CBEIF_TEXT);
		comboBoxItem.pszText = const_cast<LPWSTR>(text->c_str());
	}

	auto res = SendMessage(GetHWND(), CBEM_SETITEM, 0, reinterpret_cast<LPARAM>(&comboBoxItem));
	CHECK(res);
}

void AddressBarView::SetUserText(const std::wstring &text)
{
	SendMessage(GetHWND(), WM_SETTEXT, 0, reinterpret_cast<LPARAM>(text.c_str()));
	MarkModified(true);
}

void AddressBarView::RevertText()
{
	if (!m_permanentContents)
	{
		return;
	}

	SetDisplayedDetails(m_permanentContents->text, m_permanentContents->iconIndex);
	MarkModified(false);
}

void AddressBarView::ShowDropDown()
{
	if (!IsVisible())
	{
		return;
	}

	SetFocus(GetHWND());
	SendMessage(GetHWND(), CB_SHOWDROPDOWN, true, 0);
}

bool AddressBarView::OnKeyPressed(UINT key)
{
	switch (key)
	{
	case VK_DOWN:
		ShowDropDown();
		return true;

	default:
		if (m_delegate)
		{
			return m_delegate->OnKeyPressed(key);
		}
		return false;
	}
}

void AddressBarView::OnDropDownShown()
{
	if (!m_delegate)
	{
		return;
	}

	m_dropDownItems = m_delegate->GetDropDownItems();

	// If an item is inserted that matches the current edit text, that item will be selected. That's
	// not desirable here, so any items matching the current text are removed. Showing an item that
	// matches the current text isn't helpful anyway.
	auto currentText = GetText();
	std::erase_if(m_dropDownItems,
		[&currentText](const auto &item) { return boost::iequals(item.text, currentText); });

	for (const auto &item : m_dropDownItems)
	{
		COMBOBOXEXITEM comboBoxItem = {};
		comboBoxItem.mask = CBEIF_IMAGE | CBEIF_SELECTEDIMAGE | CBEIF_TEXT;
		comboBoxItem.iItem = -1;
		comboBoxItem.iImage = item.iconIndex;
		comboBoxItem.iSelectedImage = item.iconIndex;
		comboBoxItem.pszText = const_cast<wchar_t *>(item.text.c_str());
		auto res =
			SendMessage(GetHWND(), CBEM_INSERTITEM, 0, reinterpret_cast<LPARAM>(&comboBoxItem));
		CHECK_NE(res, -1);
	}
}

concurrencpp::null_result AddressBarView::OnDropDownItemSelected(WeakPtr<AddressBarView> weakSelf)
{
	const auto *item = weakSelf->MaybeGetSelectedDropDownItem();

	if (!item)
	{
		co_return;
	}

	auto pidl = item->pidl;

	auto *runtime = weakSelf->m_runtime;

	// CBN_SELENDOK is sent before the selection change event has finished processing. That means
	// that if a navigation occurs immediately, focus will be set to the edit control, rather than
	// the tab. So, the delegate will only be informed of the selection after the event has finished
	// processing.
	co_await concurrencpp::resume_on(runtime->GetUiThreadExecutor());

	if (!weakSelf || !weakSelf->m_delegate)
	{
		co_return;
	}

	weakSelf->m_delegate->OnDropDownItemSelected(pidl);
}

void AddressBarView::OnDropDownClosed()
{
	const auto *dropDownItem = MaybeGetSelectedDropDownItem();

	if (dropDownItem)
	{
		SetDisplayedDetails(dropDownItem->text, dropDownItem->iconIndex);
		MarkModified(true);
	}

	// Leaving the dropdown items in place is generally undesirable, since text that's typed can
	// match against an item, causing the selection to change. That not only causes the icon shown
	// in the edit control to change, it reverts the text modification flag. It's easier to simply
	// remove all dropdown items once the dropdown has been closed.
	SendMessage(GetHWND(), CB_RESETCONTENT, 0, 0);
	m_dropDownItems.clear();
}

const AddressBarDropDownItem *AddressBarView::MaybeGetSelectedDropDownItem() const
{
	int index = static_cast<int>(SendMessage(GetHWND(), CB_GETCURSEL, 0, 0));

	if (index == CB_ERR)
	{
		return nullptr;
	}

	CHECK(index >= 0 && index < static_cast<int>(m_dropDownItems.size()));
	return &m_dropDownItems[index];
}

HWND AddressBarView::GetEditControl() const
{
	return reinterpret_cast<HWND>(SendMessage(GetHWND(), CBEM_GETEDITCONTROL, 0, 0));
}

void AddressBarView::MarkModified(bool modified)
{
	SendMessage(GetEditControl(), EM_SETMODIFY, modified, 0);
}

void AddressBarView::OnFontOrDpiUpdated()
{
	NotifySizeRequirementsChanged();
}

HWND AddressBarView::GetFocusTarget() const
{
	return GetEditControl();
}
