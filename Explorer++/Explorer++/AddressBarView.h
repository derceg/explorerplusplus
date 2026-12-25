// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "MainFontSetter.h"
#include "RebarBandView.h"
#include "ViewBase.h"
#include "../Helper/WeakPtr.h"
#include "../Helper/WeakPtrFactory.h"
#include <concurrencpp/concurrencpp.h>
#include <optional>
#include <string>
#include <vector>

struct AddressBarDropDownItem;
class AddressBarViewDelegate;
struct Config;
class Runtime;

class AddressBarView : public ViewBase, public RebarBandView
{
public:
	struct TextSelection
	{
		DWORD start;
		DWORD end;

		bool operator==(const TextSelection &) const = default;
	};

	AddressBarView(ViewBase *parent, const Runtime *runtime, const Config *config);
	~AddressBarView();

	void SetDelegate(AddressBarViewDelegate *delegate);

	// RebarBandView
	HWND GetHWND() const override;
	int GetHeight() const override;

	std::wstring GetText() const;
	bool IsTextModified() const;
	void SelectAllText();
	TextSelection GetSelection() const;
	void SetSelection(const TextSelection &selection);
	void SetPermanentTextAndIcon(const std::wstring &text, int iconIndex);
	void SetPermanentIcon(int iconIndex);
	void SetUserText(const std::wstring &text);
	void RevertText();
	void ShowDropDown();

private:
	friend class AddressBarViewTestApi;

	struct PermanentContents
	{
		std::wstring text;
		int iconIndex;
	};

	static HWND CreateAddressBar(ViewBase *parent);

	LRESULT ComboBoxExSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	LRESULT EditSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
	LRESULT ParentSubclass(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	void SetDisplayedDetails(const std::optional<std::wstring> &text, int iconIndex);

	bool OnKeyPressed(UINT key);
	void OnDropDownShown();
	static concurrencpp::null_result OnDropDownItemSelected(WeakPtr<AddressBarView> weakSelf);
	void OnDropDownClosed();
	const AddressBarDropDownItem *MaybeGetSelectedDropDownItem() const;
	HWND GetEditControl() const;
	void MarkModified(bool modified);
	void OnFontOrDpiUpdated();

	// ViewBase
	HWND GetFocusTarget() const override;

	const Runtime *const m_runtime;
	AddressBarViewDelegate *m_delegate = nullptr;
	MainFontSetter m_fontSetter;
	std::optional<PermanentContents> m_permanentContents;
	std::vector<AddressBarDropDownItem> m_dropDownItems;

	WeakPtrFactory<AddressBarView> m_weakPtrFactory{ this };
};
