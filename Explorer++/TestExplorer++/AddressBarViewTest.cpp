// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "AddressBarView.h"
#include "AddressBarViewDelegate.h"
#include "AddressBarViewTestApi.h"
#include "ComStaThreadPoolExecutor.h"
#include "Config.h"
#include "PidlTestHelper.h"
#include "Runtime.h"
#include "TestParentView.h"
#include "../Helper/ShellHelper.h"
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using namespace testing;

namespace
{

class TestAddressBarViewDelegate : public AddressBarViewDelegate
{
public:
	TestAddressBarViewDelegate()
	{
		FAIL_FAST_IF_FAILED(GetDefaultFolderIconIndex(m_defaultFolderIconIndex));

		m_dropDownItems = {
			CreateDropDownItem(L"c:\\dropdown-item-1"),
			CreateDropDownItem(L"c:\\dropdown-item-2"),
			CreateDropDownItem(L"c:\\dropdown-item-3"),
		};
	}

	bool OnKeyPressed(UINT key) override
	{
		UNREFERENCED_PARAMETER(key);

		return false;
	}

	void OnBeginDrag() override
	{
	}

	void OnFocused() override
	{
	}

	std::vector<AddressBarDropDownItem> GetDropDownItems() const override
	{
		return m_dropDownItems;
	}

	MOCK_METHOD(void, OnDropDownItemSelected, (const PidlAbsolute &pidl), (override));

	const AddressBarDropDownItem &GetDropDownItemAtIndex(int index) const
	{
		CHECK(index >= 0 && index < static_cast<int>(m_dropDownItems.size()));
		return m_dropDownItems[index];
	}

private:
	AddressBarDropDownItem CreateDropDownItem(const std::wstring &path) const
	{
		return { CreateSimplePidlForTest(path), path, m_defaultFolderIconIndex };
	}

	int m_defaultFolderIconIndex;
	std::vector<AddressBarDropDownItem> m_dropDownItems;
};

}

class AddressBarViewTest : public Test
{
protected:
	AddressBarViewTest() :
		m_manualExecutor(std::make_shared<concurrencpp::manual_executor>()),
		m_runtime(m_manualExecutor, std::make_unique<ComStaThreadPoolExecutor>(1)),
		m_view(&m_parentView, &m_runtime, &m_config),
		m_testApi(&m_view)
	{
		FAIL_FAST_IF_FAILED(GetDefaultFolderIconIndex(m_defaultFolderIconIndex));

		m_view.SetDelegate(&m_delegate);
	}

	int m_defaultFolderIconIndex;

	std::shared_ptr<concurrencpp::manual_executor> m_manualExecutor;
	Runtime m_runtime;
	Config m_config;

	TestParentView m_parentView;
	TestAddressBarViewDelegate m_delegate;
	AddressBarView m_view;
	AddressBarViewTestApi m_testApi;
};

TEST_F(AddressBarViewTest, DropDownWithoutSelection)
{
	std::wstring text = L"c:\\folder";
	m_view.SetPermanentTextAndIcon(text, m_defaultFolderIconIndex);

	EXPECT_CALL(m_delegate, OnDropDownItemSelected(_)).Times(0);

	m_testApi.SimulateDropDown();

	// The view invokes OnDropDownItemSelected() from a task run on the UI thread executor. So,
	// running the executor gives the task a chance to execute.
	m_manualExecutor->loop(std::numeric_limits<size_t>::max());

	// The dropdown was shown, but no item was selected, so the original text should remain in
	// place.
	EXPECT_EQ(m_view.GetText(), text);
	EXPECT_FALSE(m_view.IsTextModified());
}

TEST_F(AddressBarViewTest, DropDownWithSelection)
{
	m_view.SetPermanentTextAndIcon(L"c:\\folder", m_defaultFolderIconIndex);

	EXPECT_CALL(m_delegate, OnDropDownItemSelected(_)).Times(0);

	int index = 1;
	m_testApi.SimulateDropDown(
		AddressBarViewTestApi::DropDownSelection{ .index = index, .accepted = false });
	m_manualExecutor->loop(std::numeric_limits<size_t>::max());

	EXPECT_EQ(m_view.GetText(), m_delegate.GetDropDownItemAtIndex(index).text);
	EXPECT_TRUE(m_view.IsTextModified());
}

TEST_F(AddressBarViewTest, DropDownWithAppliedSelection)
{
	m_view.SetPermanentTextAndIcon(L"c:\\folder", m_defaultFolderIconIndex);

	int index = 2;
	EXPECT_CALL(m_delegate, OnDropDownItemSelected(m_delegate.GetDropDownItemAtIndex(index).pidl));

	m_testApi.SimulateDropDown(
		AddressBarViewTestApi::DropDownSelection{ .index = index, .accepted = true });
	m_manualExecutor->loop(std::numeric_limits<size_t>::max());
}
