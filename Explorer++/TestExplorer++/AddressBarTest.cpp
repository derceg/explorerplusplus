// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "AddressBar.h"
#include "AddressBarView.h"
#include "AddressBarViewTestApi.h"
#include "BrowserFake.h"
#include "BrowserTestBase.h"
#include "BrowserView.h"
#include "PidlTestHelper.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "Tab.h"
#include "../Helper/DataObjectImpl.h"
#include "../Helper/DragDropHelper.h"
#include <gtest/gtest.h>
#include <memory>

using namespace testing;

class AddressBarTest : public BrowserTestBase
{
protected:
	AddressBarTest() :
		m_browser(AddBrowser()),
		m_addressBarView(
			std::make_unique<AddressBarView>(m_browser->GetView(), &m_runtime, &m_config)),
		m_addressBar(std::make_unique<AddressBar>(m_addressBarView.get(), m_browser, &m_tabEvents,
			&m_shellBrowserEvents, &m_navigationEvents, &m_frequentLocationsModel, &m_runtime,
			&m_iconFetcher)),
		m_addressBarViewTestApi(std::make_unique<AddressBarViewTestApi>(m_addressBarView.get()))
	{
	}

	BrowserFake *const m_browser;
	std::unique_ptr<AddressBarView> m_addressBarView;
	std::unique_ptr<AddressBar> m_addressBar;
	std::unique_ptr<AddressBarViewTestApi> m_addressBarViewTestApi;
};

TEST_F(AddressBarTest, DisplayUpdateAfterNavigation)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"c:\\");

	auto *browser2 = AddBrowser();
	auto *tab3 = browser2->AddTab(L"c:\\");

	std::wstring path = L"c:\\path\\to\\folder";
	NavigateTab(tab1, path);
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));

	// tab2 isn't active, so navigations in it should be ignored by the address bar. The path shown
	// should still be the original path.
	NavigateTab(tab2, L"d:\\");
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));

	// tab3 is in a different browser window, so navigations in it should also be ignored.
	NavigateTab(tab3, L"e:\\");
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));
}

TEST_F(AddressBarTest, DisplayUpdateAfterTabSwitch)
{
	std::wstring path1 = L"c:\\path1";
	m_browser->AddTab(path1);

	std::wstring path2 = L"c:\\path2";
	m_browser->AddTab(path2);

	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path1));
	m_browser->GetActiveTabBar()->SelectTabAtIndex(1);
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path2));
}

TEST_F(AddressBarTest, TextSelectionAfterTabSwitch)
{
	m_browser->AddTab(L"c:\\path\\to\\folder");
	m_browser->AddTab(L"d:\\");

	AddressBarView::TextSelection selection = { 2, 6 };
	m_addressBarView->SetSelection(selection);

	m_browser->GetActiveTabBar()->SelectTabAtIndex(1);

	// Switching back to the original tab should result in the text selection being restored.
	m_browser->GetActiveTabBar()->SelectTabAtIndex(0);
	EXPECT_EQ(m_addressBarView->GetSelection(), selection);
}

TEST_F(AddressBarTest, UserTextAfterNavigation)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	auto *tab2 = m_browser->AddTab(L"d:\\");

	std::wstring userText = L"c:\\updated\\path";
	m_addressBarView->SetUserText(userText);

	std::wstring path = L"c:\\path\\to\\folder";
	NavigateTab(tab1, path);
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));
	EXPECT_FALSE(m_addressBarView->IsTextModified());

	m_addressBarView->SetUserText(userText);

	// tab2 isn't active, so the text in the address bar shouldn't change.
	NavigateTab(tab2, L"e:\\");
	EXPECT_EQ(m_addressBarView->GetText(), userText);
	EXPECT_TRUE(m_addressBarView->IsTextModified());
}

TEST_F(AddressBarTest, UserTextAfterTabSwitch)
{
	m_browser->AddTab(L"c:\\");

	std::wstring path = L"d:\\";
	m_browser->AddTab(path);

	std::wstring userText = L"c:\\updated\\path";
	m_addressBarView->SetUserText(userText);

	m_browser->GetActiveTabBar()->SelectTabAtIndex(1);
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));
	EXPECT_FALSE(m_addressBarView->IsTextModified());

	// Switching back to the original tab should result in the user text being restored.
	m_browser->GetActiveTabBar()->SelectTabAtIndex(0);
	EXPECT_EQ(m_addressBarView->GetText(), userText);
	EXPECT_TRUE(m_addressBarView->IsTextModified());
}

TEST_F(AddressBarTest, UserTextAfterTabSwitchAndNavigation)
{
	auto *tab1 = m_browser->AddTab(L"c:\\");
	m_browser->AddTab(L"d:\\");

	m_addressBarView->SetUserText(L"c:\\updated\\path");

	m_browser->GetActiveTabBar()->SelectTabAtIndex(1);

	std::wstring path = L"c:\\path\\to\\folder";
	NavigateTab(tab1, path);

	// As the original tab was navigated, the user text should be dropped.
	m_browser->GetActiveTabBar()->SelectTabAtIndex(0);
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));
	EXPECT_FALSE(m_addressBarView->IsTextModified());
}

TEST_F(AddressBarTest, UserTextPreservedAfterIconRetrieval)
{
	m_browser->AddTab(L"c:\\");
	EXPECT_TRUE(m_iconFetcher.HasPendingRequests());

	std::wstring userText = L"c:\\updated\\path";
	m_addressBarView->SetUserText(userText);

	// If an updated icon is retrieved for the current folder, any text the user has entered should
	// remain in place, rather than being overwritten.
	m_iconFetcher.CompletePendingRequests();
	EXPECT_EQ(m_addressBarView->GetText(), userText);
	EXPECT_TRUE(m_addressBarView->IsTextModified());
}

TEST_F(AddressBarTest, OpenItemOnEnter)
{
	auto *tab = m_browser->AddTab(L"c:\\original\\path");

	std::wstring updatedPath = L"c:\\updated\\path";
	m_addressBarView->SetUserText(updatedPath);
	auto *delegate = m_addressBarViewTestApi->GetDelegate();
	EXPECT_TRUE(delegate->OnKeyPressed(VK_RETURN));

	// The key press above should have resulted in a navigation in the active tab.
	EXPECT_EQ(tab->GetShellBrowser()->GetNavigationController()->GetNumHistoryEntries(), 2);
	EXPECT_EQ(tab->GetShellBrowser()->GetDirectory(), CreateSimplePidlForTest(updatedPath));
}

TEST_F(AddressBarTest, RevertTextOnEscape)
{
	std::wstring path = L"c:\\path";
	m_browser->AddTab(path);

	m_addressBarView->SetUserText(L"c:\\path\\to\\second\\folder");

	// This should result in the text being reverted back to the original text.
	auto *delegate = m_addressBarViewTestApi->GetDelegate();
	EXPECT_TRUE(delegate->OnKeyPressed(VK_ESCAPE));
	EXPECT_THAT(m_addressBarView->GetText(), StrCaseEq(path));
	EXPECT_FALSE(m_addressBarView->IsTextModified());
}

TEST_F(AddressBarTest, ActiveTargetOnFocus)
{
	auto *commandTargetManager = m_browser->GetCommandTargetManager();
	EXPECT_NE(commandTargetManager->GetCurrentTarget(), m_addressBar.get());

	// When the address bar receives focus, it should mark itself as the active target.
	auto *delegate = m_addressBarViewTestApi->GetDelegate();
	delegate->OnFocused();
	EXPECT_EQ(commandTargetManager->GetCurrentTarget(), m_addressBar.get());
}

TEST_F(AddressBarTest, OpenDropDownItem)
{
	auto *tab = m_browser->AddTab(L"c:\\path");

	auto *delegate = m_addressBarViewTestApi->GetDelegate();
	auto pidl = CreateSimplePidlForTest(L"c:\\updated\\path");
	delegate->OnDropDownItemSelected(pidl);

	EXPECT_EQ(tab->GetShellBrowser()->GetNavigationController()->GetNumHistoryEntries(), 2);
	EXPECT_EQ(tab->GetShellBrowser()->GetDirectory(), pidl);
}

TEST_F(AddressBarTest, IconRetrievalAfterDestruction)
{
	// Doing this will cause the address bar to queue at least one icon retrieval task.
	m_browser->AddTab(L"c:\\");
	EXPECT_TRUE(m_iconFetcher.HasPendingRequests());

	m_addressBar.reset();
	m_addressBarView.reset();
	m_addressBarViewTestApi.reset();

	// This will cause the pending icon retrieval task(s) to return. This should be safe, even
	// though the address bar has been destroyed.
	m_iconFetcher.CompletePendingRequests();
}

TEST_F(AddressBarTest, DropShellItem)
{
	m_browser->AddTab(L"c:\\");

	wil::com_ptr_nothrow<IDataObject> dataObject;
	auto droppedPidl = CreateSimplePidlForTest(L"d:\\drop-folder", nullptr, ShellItemType::Folder);
	ASSERT_HRESULT_SUCCEEDED(CreateDataObjectForShellTransfer({ droppedPidl }, &dataObject));

	POINT dropPt = { 0, 0 };
	ASSERT_TRUE(ClientToScreen(m_addressBarView->GetHWND(), &dropPt));

	auto effect =
		m_addressBar->SimulateDropForTest(dataObject.get(), MK_LBUTTON, dropPt, DROPEFFECT_COPY);
	ASSERT_EQ(effect, static_cast<DWORD>(DROPEFFECT_COPY));

	EXPECT_EQ(m_browser->GetActiveShellBrowser()->GetDirectory(), droppedPidl);
}

TEST_F(AddressBarTest, DropText)
{
	m_browser->AddTab(L"c:\\");

	auto dataObject = winrt::make<DataObjectImpl>();
	std::wstring droppedText = L"e:\\path\\to\\folder";
	ASSERT_HRESULT_SUCCEEDED(SetTextOnDataObject(dataObject.get(), droppedText));

	POINT dropPt = { 0, 0 };
	ASSERT_TRUE(ClientToScreen(m_addressBarView->GetHWND(), &dropPt));

	auto effect =
		m_addressBar->SimulateDropForTest(dataObject.get(), MK_LBUTTON, dropPt, DROPEFFECT_COPY);
	ASSERT_EQ(effect, static_cast<DWORD>(DROPEFFECT_COPY));

	// Dropping text onto the address bar should result in the display text being updated and the
	// modification flag being set (so that pressing escape will revert back to the original text).
	EXPECT_EQ(m_addressBarView->GetText(), droppedText);
	EXPECT_EQ(m_addressBarView->GetSelection(),
		AddressBarView::TextSelection(0, static_cast<DWORD>(droppedText.size())));
	EXPECT_TRUE(m_addressBarView->IsTextModified());
}
