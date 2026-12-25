// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "BrowserFake.h"
#include "AppServices.h"
#include "BrowserList.h"
#include "BrowserView.h"
#include "BrowserViewFake.h"
#include "BrowserViewImpl.h"
#include "Config.h"
#include "PidlTestHelper.h"
#include "RebarBandStorageData.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "ShellBrowserFake.h"
#include "Tab.h"
#include "TabBarView.h"
#include "TabEvents.h"
#include "TabStorage.h"
#include "WindowStorage.h"

BrowserFake::BrowserFake(const WindowStorageData &storageData, ViewType viewType,
	ShellBrowserFactory *shellBrowserFactory, AppServices *appServices,
	ClosedCallback closedCallback) :
	m_closedCallback(std::move(closedCallback)),
	m_view(CreateView(storageData, viewType, appServices)),
	m_config(appServices->GetConfig()),
	m_browserList(appServices->GetBrowserList()),
	m_browserPane(m_view.get(), this, shellBrowserFactory, appServices)
{
	for (const auto &tab : storageData.tabs)
	{
		if (tab.pidl.HasValue())
		{
			AddTab(tab.pidl, tab.tabSettings);
		}
		else
		{
			AddTab(tab.directory, tab.tabSettings);
		}
	}

	auto *tabBar = GetActiveTabBar();

	if (storageData.selectedTab >= 0 && storageData.selectedTab < tabBar->GetNumTabs())
	{
		tabBar->SelectTabAtIndex(storageData.selectedTab);
	}

	m_browserList->AddBrowser(this);
}

BrowserFake::~BrowserFake() = default;

std::unique_ptr<BrowserView> BrowserFake::CreateView(const WindowStorageData &storageData,
	ViewType viewType, AppServices *appServices)
{
	if (viewType == ViewType::Real)
	{
		return std::make_unique<BrowserViewImpl>(this, storageData.bounds,
			BrowserViewImpl::PanelSizes{}, appServices);
	}
	else
	{
		return std::make_unique<BrowserViewFake>(storageData.bounds);
	}
}

BrowserView *BrowserFake::GetView()
{
	return m_view.get();
}

const BrowserView *BrowserFake::GetView() const
{
	return m_view.get();
}

BrowserCommandController *BrowserFake::GetCommandController()
{
	return nullptr;
}

void BrowserFake::OnActivated()
{
}

BrowserPane *BrowserFake::GetActivePane()
{
	return &m_browserPane;
}

const BrowserPane *BrowserFake::GetActivePane() const
{
	return &m_browserPane;
}

TabBar *BrowserFake::GetActiveTabBar()
{
	return GetActivePane()->GetTabBar();
}

const TabBar *BrowserFake::GetActiveTabBar() const
{
	return GetActivePane()->GetTabBar();
}

Tab *BrowserFake::CreateTabFromPreservedTab(const PreservedTab *tab)
{
	return &GetActiveTabBar()->CreateNewTab(*tab);
}

void BrowserFake::OpenDefaultItem(OpenFolderDisposition openFolderDisposition)
{
	OpenItem(m_config->defaultTabDirectory, openFolderDisposition);
}

void BrowserFake::OpenItem(const std::wstring &itemPath,
	OpenFolderDisposition openFolderDisposition)
{
	auto pidl = CreateSimplePidlForTest(itemPath);
	OpenItem(pidl.Raw(), openFolderDisposition);
}

void BrowserFake::OpenItem(PCIDLIST_ABSOLUTE pidlItem, OpenFolderDisposition openFolderDisposition)
{
	SFGAOF attributes = SFGAO_FOLDER | SFGAO_STREAM;
	HRESULT hr = GetItemAttributes(pidlItem, &attributes);

	if (FAILED(hr))
	{
		return;
	}

	if (WI_IsFlagClear(attributes, SFGAO_FOLDER)
		|| WI_AreAllFlagsSet(attributes, SFGAO_FOLDER | SFGAO_STREAM))
	{
		OpenFileItem(pidlItem, L"");
		return;
	}

	if (openFolderDisposition == OpenFolderDisposition::CurrentTab)
	{
		if (m_config->alwaysOpenNewTab)
		{
			openFolderDisposition = OpenFolderDisposition::ForegroundTab;
		}
	}
	else if (openFolderDisposition == OpenFolderDisposition::NewTabDefault)
	{
		openFolderDisposition = m_config->openTabsInForeground
			? OpenFolderDisposition::ForegroundTab
			: OpenFolderDisposition::BackgroundTab;
	}
	else if (openFolderDisposition == OpenFolderDisposition::NewTabAlternate)
	{
		openFolderDisposition = m_config->openTabsInForeground
			? OpenFolderDisposition::BackgroundTab
			: OpenFolderDisposition::ForegroundTab;
	}

	switch (openFolderDisposition)
	{
	case OpenFolderDisposition::CurrentTab:
	{
		auto navigateParams = NavigateParams::Normal(pidlItem);
		GetActiveShellBrowser()->GetNavigationController()->Navigate(navigateParams);
	}
	break;

	case OpenFolderDisposition::BackgroundTab:
	{
		auto navigateParams = NavigateParams::Normal(pidlItem);
		GetActiveTabBar()->CreateNewTab(navigateParams);
	}
	break;

	case OpenFolderDisposition::ForegroundTab:
	{
		auto navigateParams = NavigateParams::Normal(pidlItem);
		GetActiveTabBar()->CreateNewTab(navigateParams, { .selected = true });
	}
	break;

	// This case isn't handled yet.
	case OpenFolderDisposition::NewWindow:
		break;

	// These values are transformed above, so don't need to be handled here.
	case OpenFolderDisposition::NewTabDefault:
	case OpenFolderDisposition::NewTabAlternate:
		break;
	}
}

void BrowserFake::OpenFileItem(const std::wstring &itemPath, const std::wstring &parameters)
{
	auto pidl = CreateSimplePidlForTest(itemPath);
	OpenFileItem(pidl.Raw(), parameters);
}

void BrowserFake::OpenFileItem(PCIDLIST_ABSOLUTE pidlItem, const std::wstring &parameters)
{
	// No action is taken to open files here.
	UNREFERENCED_PARAMETER(pidlItem);
	UNREFERENCED_PARAMETER(parameters);
}

ShellBrowser *BrowserFake::GetActiveShellBrowser()
{
	return GetActiveTabBar()->GetSelectedTab().GetShellBrowser();
}

const ShellBrowser *BrowserFake::GetActiveShellBrowser() const
{
	return GetActiveTabBar()->GetSelectedTab().GetShellBrowser();
}

WindowStorageData BrowserFake::GetStorageData() const
{
	WINDOWPLACEMENT placement = {};
	placement.length = sizeof(placement);
	BOOL res = GetWindowPlacement(m_view->GetHWND(), &placement);
	CHECK(res);

	const auto *tabBar = GetActiveTabBar();

	return { .bounds = placement.rcNormalPosition,
		.showState = NativeShowStateToShowState(placement.showCmd),
		.tabs = tabBar->GetStorageData(),
		.selectedTab = tabBar->GetSelectedTabIndex() };
}

void BrowserFake::TryClose()
{
}

void BrowserFake::Close()
{
	GetActiveTabBar()->CloseAllTabs();
	m_browserList->RemoveBrowser(this);
	m_view->Destroy();
	m_closedCallback(this);
}

void BrowserFake::NotifyTopLevelMenuShown()
{
}

void BrowserFake::NotifyTopLevelMenuClosed()
{
}

void BrowserFake::SetMenuHelpText(const std::wstring &text)
{
	UNREFERENCED_PARAMETER(text);
}

void BrowserFake::SetWorkspaceBounds(const RECT &bounds)
{
	WINDOWPLACEMENT placement = {};
	placement.length = sizeof(placement);
	BOOL res = GetWindowPlacement(m_view->GetHWND(), &placement);
	CHECK(res);

	placement.showCmd = SW_HIDE;
	placement.rcNormalPosition = bounds;
	res = SetWindowPlacement(m_view->GetHWND(), &placement);
	CHECK(res);
}

int BrowserFake::AddTabAndReturnId(const std::wstring &path, const TabSettings &tabSettings,
	PidlAbsolute *outputPidl)
{
	const auto &tab = AddTab(path, tabSettings, outputPidl);
	return tab->GetId();
}

Tab *BrowserFake::AddTab(const std::wstring &path, const TabSettings &tabSettings,
	PidlAbsolute *outputPidl)
{
	auto pidl = CreateSimplePidlForTest(path);
	wil::assign_to_opt_param(outputPidl, pidl);
	return AddTab(pidl, tabSettings);
}

Tab *BrowserFake::AddTab(const PidlAbsolute &pidl, const TabSettings &tabSettings)
{
	auto navigateParams = NavigateParams::Normal(pidl.Raw());
	auto &tab = GetActiveTabBar()->CreateNewTab(navigateParams, tabSettings);
	return &tab;
}
