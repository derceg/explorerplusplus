// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "Explorer++.h"
#include "AddressBar.h"
#include "AppInfo.h"
#include "AppServices.h"
#include "ApplicationToolbar.h"
#include "Bookmarks/UI/BookmarksToolbar.h"
#include "BrowserCommands.h"
#include "BrowserList.h"
#include "ColumnStorage.h"
#include "Config.h"
#include "DisplayWindow.h"
#include "DrivesToolbar.h"
#include "EventScope.h"
#include "FeatureList.h"
#include "FmtWrapper.h"
#include "FoldersPane.h"
#include "FoldersPaneView.h"
#include "MainMenu.h"
#include "MainRebar.h"
#include "MainRebarView.h"
#include "MainResource.h"
#include "MainToolbar.h"
#include "RebarBandStorageData.h"
#include "ResourceLoader.h"
#include "Runtime.h"
#include "ShellBrowser/NavigateParams.h"
#include "ShellBrowser/ShellBrowserImpl.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "ShellTreeView/ShellTreeView.h"
#include "StatusBar.h"
#include "TabEvents.h"
#include "TabRestorer.h"
#include "TabStorage.h"
#include "WindowStorage.h"
#include "../Helper/WindowSubclass.h"
#include <fmt/xchar.h>
#include <ranges>

Explorerplusplus::Explorerplusplus(const WindowStorageData &storageData,
	ShellBrowserFactory *shellBrowserFactory, AppServices *appServices,
	ClosedCallback closedCallback) :
	m_appServices(appServices),
	m_closedCallback(std::move(closedCallback)),
	m_config(appServices->GetConfig()),
	m_acceleratorManager(appServices->GetAcceleratorManager()),
	m_browserList(appServices->GetBrowserList()),
	m_tabEvents(appServices->GetTabEvents()),
	m_shellBrowserEvents(appServices->GetShellBrowserEvents()),
	m_navigationEvents(appServices->GetNavigationEvents()),
	m_resourceLoader(appServices->GetResourceLoader()),
	m_view(this, storageData.bounds,
		{ storageData.treeViewWidth, storageData.displayWindowWidth,
			storageData.displayWindowHeight },
		appServices),
	m_commandController(this, appServices),
	m_applicationExecutor(this),
	m_taskbarTabManager(this, m_appServices,
		[]() { return wil::CoCreateInstanceNoThrow<ITaskbarList4>(CLSID_TaskbarList); })
{
	m_mainWindowSubclass = std::make_unique<WindowSubclass>(m_view.GetHWND(),
		std::bind_front(&Explorerplusplus::WindowProcedure, this));

	Initialize(storageData, shellBrowserFactory);

	auto showState = (storageData.showState == WindowShowState::Minimized) ? WindowShowState::Normal
																		   : storageData.showState;
	m_view.Show(showState);

	m_browserList->AddBrowser(this);
}

Explorerplusplus::~Explorerplusplus() = default;

void Explorerplusplus::Initialize(const WindowStorageData &storageData,
	ShellBrowserFactory *shellBrowserFactory)
{
	InitializeTabObservers();

	InitializeMainMenu();
	CreateMainRebarAndChildren(storageData);
	CreateFolderControls();

	m_browserPane = std::make_unique<BrowserPane>(m_view.GetBrowserPaneView(), this,
		shellBrowserFactory, m_appServices);

	m_displayWindow =
		std::make_unique<DisplayWindow>(m_view.GetDisplayWindowView(), this, m_appServices);

	m_statusBar = std::make_unique<StatusBar>(m_view.GetStatusBarView(), this, m_config,
		m_tabEvents, m_shellBrowserEvents, m_navigationEvents, m_resourceLoader);

	CreateInitialTabs(storageData);

	SetLifecycleState(LifecycleState::Main);

	for (auto &tab : GetActivePane()->GetTabBar()->GetAllTabs() | std::views::values)
	{
		auto *shellBrowser = tab->GetShellBrowser();

		if (shellBrowser->GetFolderSettings().autoArrangeEnabled)
		{
			continue;
		}

		// When auto arrange is off, items won't be arranged automatically. That means that items
		// will be positioned to match the initial width of the window. As the layout will change
		// after the tabs have been created, it's necessary to manually trigger an arrange call
		// here.
		shellBrowser->ArrangeIcons();
	}
}

void Explorerplusplus::InitializeTabObservers()
{
	m_connections.push_back(m_tabEvents->AddPreRemovalObserver(
		std::bind_front(&Explorerplusplus::OnTabPreRemoval, this), TabEventScope::ForBrowser(*this),
		boost::signals2::at_back));
	m_connections.push_back(m_tabEvents->AddRemovedObserver(
		std::bind_front(&Explorerplusplus::OnTabRemoved, this), TabEventScope::ForBrowser(*this)));
}

void Explorerplusplus::InitializeMainMenu()
{
	m_mainMenu = std::make_unique<MainMenu>(m_view.GetMainMenuView(), this, m_appServices);

	// The menu is built after being assigned to the window, so the menu bar needs to be explicitly
	// redrawn.
	m_view.RedrawMenuBar();
}

void Explorerplusplus::CreateMainRebarAndChildren(const WindowStorageData &storageData)
{
	m_mainToolbar = std::make_unique<MainToolbar>(m_view.GetMainToolbarView(),
		storageData.mainToolbarLayout, this, m_appServices, m_appServices->GetShellIconLoader());

	m_addressBar = std::make_unique<AddressBar>(m_view.GetAddressBarView(), this, m_tabEvents,
		m_shellBrowserEvents, m_navigationEvents, m_appServices->GetRuntime(),
		m_appServices->GetIconFetcher());

	m_bookmarksToolbar =
		std::make_unique<BookmarksToolbar>(m_view.GetBookmarksToolbarView(), this, m_appServices);

	m_drivesToolbar = std::make_unique<DrivesToolbar>(m_view.GetDrivesToolbarView(),
		m_appServices->GetDriveModel(), this, m_acceleratorManager, m_resourceLoader);

	m_applicationToolbar = std::make_unique<Applications::ApplicationToolbar>(
		m_view.GetApplicationToolbarView(), m_appServices->GetApplicationModel(),
		&m_applicationExecutor, this, m_acceleratorManager, m_resourceLoader);

	std::vector<MainRebar::BandDefinition> bandDefinitions = {
		{ REBAR_BAND_ID_MAIN_TOOLBAR, m_mainToolbar.get(), &m_config->showMainToolbar,
			ToolbarOptionsMenu::Source::MainToolbar },
		{ REBAR_BAND_ID_ADDRESS_BAR, m_addressBar.get(), &m_config->showAddressBar,
			ToolbarOptionsMenu::Source::AddressBar },
		{ REBAR_BAND_ID_BOOKMARKS_TOOLBAR, m_bookmarksToolbar.get(),
			&m_config->showBookmarksToolbar, ToolbarOptionsMenu::Source::BookmarksToolbar },
		{ REBAR_BAND_ID_DRIVES_TOOLBAR, m_drivesToolbar.get(), &m_config->showDrivesToolbar,
			ToolbarOptionsMenu::Source::DrivesToolbar },
		{ REBAR_BAND_ID_APPLICATIONS_TOOLBAR, m_applicationToolbar.get(),
			&m_config->showApplicationToolbar, ToolbarOptionsMenu::Source::ApplicationToolbar },
	};

	m_mainRebar = std::make_unique<MainRebar>(m_view.GetMainRebarView(), bandDefinitions,
		storageData.mainRebarInfo, this, m_appServices);
}

void Explorerplusplus::CreateFolderControls()
{
	auto *foldersPaneView = m_view.GetFoldersPaneView();
	m_foldersPane = std::make_unique<FoldersPane>(foldersPaneView, m_config, this,
		m_acceleratorManager, m_resourceLoader);

	m_shellTreeView = ShellTreeView::Create(foldersPaneView->GetHWND(), this, m_appServices);
	foldersPaneView->SetTreeView(m_shellTreeView->GetHWND());
}

void Explorerplusplus::OnTabPreRemoval(const Tab &tab, int index)
{
	UNREFERENCED_PARAMETER(index);

	// It's only necessary to begin shutdown if it hasn't already started. Shutdown will be started
	// elsewhere if the user explicitly closes the window. So, it's only necessary to shutdown here
	// if the user implicitly closes the window by closing the last tab.
	if (tab.GetTabBar()->GetNumTabs() == 1 && GetLifecycleState() == LifecycleState::Main)
	{
		BeginShutdown();
	}
}

void Explorerplusplus::OnTabRemoved(const Tab &tab)
{
	if (tab.GetTabBar()->GetNumTabs() == 0)
	{
		// The last tab has been closed, so the window should be closed as well. However, it's not
		// possible to close the window within this listener. Firstly, because there could be other
		// listeners that run after this one. Secondly, because the Tab object relies on items that
		// are owned by this class, so destroying this class (by destroying the window) needs to be
		// done only after the listeners have all finished running.
		ScheduleFinishShutdown(m_weakPtrFactory.GetWeakPtr(), m_appServices->GetRuntime());
	}
}

void Explorerplusplus::CreateInitialTabs(const WindowStorageData &storageData)
{
	CreateTabsFromStorageData(storageData);

	if (GetActivePane()->GetTabBar()->GetNumTabs() == 0)
	{
		GetActivePane()->GetTabBar()->CreateNewTabInDefaultDirectory({});
	}
}

void Explorerplusplus::CreateTabsFromStorageData(const WindowStorageData &storageData)
{
	int index = 0;

	for (const auto &loadedTab : storageData.tabs)
	{
		// It's important that the index is set on the tab. That's because the
		// openNewTabNextToCurrent setting will alter the index at which a tab is created. If that
		// setting was enabled and the index wasn't explicitly set here, the first tab would be
		// created and selected, and each additional tab would be created to the immediate right of
		// the first tab.
		auto tabSettings = loadedTab.tabSettings;
		tabSettings.index = index;

		auto validatedColumns = loadedTab.columns;

		if (validatedColumns)
		{
			ValidateColumns(*validatedColumns);
		}

		PidlAbsolute directory;

		if (loadedTab.pidl.HasValue())
		{
			directory = loadedTab.pidl;
		}
		else
		{
			HRESULT hr = SHParseDisplayName(loadedTab.directory.c_str(), nullptr,
				PidlOutParam(directory), 0, nullptr);

			if (FAILED(hr))
			{
				continue;
			}
		}

		auto navigateParams = NavigateParams::Normal(directory.Raw());
		navigateParams.itemsToSelect = loadedTab.itemsToSelect;
		GetActivePane()->GetTabBar()->CreateNewTab(navigateParams, tabSettings,
			loadedTab.folderSettings ? &*loadedTab.folderSettings : nullptr,
			validatedColumns ? &*validatedColumns : nullptr);

		index++;
	}

	if (storageData.selectedTab >= 0
		&& storageData.selectedTab < GetActivePane()->GetTabBar()->GetNumTabs())
	{
		GetActivePane()->GetTabBar()->SelectTabAtIndex(storageData.selectedTab);
	}
}

Tab *Explorerplusplus::CreateTabFromPreservedTab(const PreservedTab *tab)
{
	return &GetActivePane()->GetTabBar()->CreateNewTab(*tab);
}

void Explorerplusplus::OpenDefaultItem(OpenFolderDisposition openFolderDisposition)
{
	OpenItem(m_config->defaultTabDirectory, openFolderDisposition);
}

void Explorerplusplus::OpenItem(const std::wstring &itemPath,
	OpenFolderDisposition openFolderDisposition)
{
	unique_pidl_absolute pidlItem;
	HRESULT hr = ParseDisplayNameForNavigation(itemPath, pidlItem);

	if (SUCCEEDED(hr))
	{
		OpenItem(pidlItem.get(), openFolderDisposition);
	}
}

void Explorerplusplus::OpenItem(PCIDLIST_ABSOLUTE pidlItem,
	OpenFolderDisposition openFolderDisposition)
{
	SFGAOF attributes = SFGAO_FOLDER | SFGAO_STREAM | SFGAO_LINK;
	HRESULT hr = GetItemAttributes(pidlItem, &attributes);

	if (FAILED(hr))
	{
		return;
	}

	if (WI_AreAllFlagsSet(attributes, SFGAO_FOLDER | SFGAO_STREAM))
	{
		// This is container file. Examples of these files include:
		//
		// - .7z
		// - .cab
		// - .search-ms
		// - .zip

		if (m_config->openContainerFiles)
		{
			OpenFolderItem(pidlItem, openFolderDisposition);
		}
		else
		{
			OpenFileItem(pidlItem, L"");
		}
	}
	else if (WI_IsFlagSet(attributes, SFGAO_FOLDER))
	{
		OpenFolderItem(pidlItem, openFolderDisposition);
	}
	else if (WI_IsFlagSet(attributes, SFGAO_LINK))
	{
		OpenShortcutItem(pidlItem, openFolderDisposition);
	}
	else
	{
		OpenFileItem(pidlItem, L"");
	}
}

void Explorerplusplus::OpenShortcutItem(PCIDLIST_ABSOLUTE pidlItem,
	OpenFolderDisposition openFolderDisposition)
{
	PidlAbsolute target;
	HRESULT hr = MaybeResolveLinkTarget(m_view.GetHWND(), pidlItem, target);

	if (FAILED(hr))
	{
		// If the target doesn't exist, MaybeResolveLinkTarget() will show an error message to the
		// user. So, that case doesn't need to be handled at all here.
		return;
	}

	bool openAsFolder = false;

	SFGAOF targetAttributes = SFGAO_FOLDER | SFGAO_STREAM;
	hr = GetItemAttributes(target.Raw(), &targetAttributes);

	if (SUCCEEDED(hr))
	{
		bool isFolder = WI_IsFlagSet(targetAttributes, SFGAO_FOLDER)
			&& WI_IsFlagClear(targetAttributes, SFGAO_STREAM);
		bool isContainerFile = WI_IsFlagSet(targetAttributes, SFGAO_FOLDER)
			&& WI_IsFlagSet(targetAttributes, SFGAO_STREAM);

		openAsFolder = isFolder || (isContainerFile && m_config->openContainerFiles);
	}

	if (openAsFolder)
	{
		// This is a shortcut to a folder item or container file. In either case, it should be
		// opened here, rather than being opened via the shell (since opening the shortcut via the
		// shell will result in the item being opened in the default file manager).
		OpenFolderItem(target.Raw(), openFolderDisposition);
	}
	else
	{
		// If the shortcut file points to something other than a folder/container file, the shortcut
		// should be opened via the shell. It's important to do that, rather than executing the
		// target directly, since the shortcut can have various start options defined (e.g.
		// parameters, initial directory, window state). Those options won't be applied if the
		// target is simply executed.
		//
		// This branch will also be taken if the shortcut points to a .zip file and .zip file
		// handling is turned off. In that situation, the shortcut should still be opened via the
		// shell. That's because at least one of the shortcut options (window state) will be applied
		// when opening the shortcut. That won't be the case if the target is executed directly.
		OpenFileItem(pidlItem, L"");
	}
}

void Explorerplusplus::OpenFolderItem(PCIDLIST_ABSOLUTE pidlItem,
	OpenFolderDisposition openFolderDisposition)
{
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
		Tab &tab = GetActivePane()->GetTabBar()->GetSelectedTab();
		auto navigateParams = NavigateParams::Normal(pidlItem);
		tab.GetShellBrowser()->GetNavigationController()->Navigate(navigateParams);
	}
	break;

	case OpenFolderDisposition::BackgroundTab:
	{
		auto navigateParams = NavigateParams::Normal(pidlItem);
		GetActivePane()->GetTabBar()->CreateNewTab(navigateParams);
	}
	break;

	case OpenFolderDisposition::ForegroundTab:
	{
		auto navigateParams = NavigateParams::Normal(pidlItem);
		GetActivePane()->GetTabBar()->CreateNewTab(navigateParams, { .selected = true });
	}
	break;

	case OpenFolderDisposition::NewWindow:
		OpenDirectoryInNewWindow(pidlItem);
		break;

	default:
		DCHECK(false) << "Unhandled disposition";
		break;
	}
}

void Explorerplusplus::OpenDirectoryInNewWindow(PCIDLIST_ABSOLUTE pidlDirectory)
{
	if (m_appServices->GetFeatureList()->IsEnabled(Feature::MultipleWindowsPerSession))
	{
		BrowserCommands::NewWindow(this, m_appServices->GetBrowserWindowFactory(),
			{ { .pidl = pidlDirectory } });
	}
	else
	{
		// Create a new instance of this program, with the specified path as an argument.
		std::wstring path;
		GetDisplayName(pidlDirectory, SHGDN_FORPARSING, path);

		TCHAR szParameters[512];
		StringCchPrintf(szParameters, std::size(szParameters), _T("\"%s\""), path.c_str());

		LaunchCurrentProcess(m_view.GetHWND(), szParameters);
	}
}

void Explorerplusplus::OpenFileItem(const std::wstring &itemPath, const std::wstring &parameters)
{
	auto shellBrowser = GetActiveShellBrowser();
	auto workingDirectory = MaybeGetWorkingDirectoryForFolder(shellBrowser->GetDirectory());
	ExecuteFileAction(m_view.GetHWND(), itemPath, L"", parameters,
		workingDirectory ? *workingDirectory : L"");
}

void Explorerplusplus::OpenFileItem(PCIDLIST_ABSOLUTE pidlItem, const std::wstring &parameters)
{
	auto shellBrowser = GetActiveShellBrowser();
	auto workingDirectory = MaybeGetWorkingDirectoryForFolder(shellBrowser->GetDirectory());
	ExecuteFileAction(m_view.GetHWND(), pidlItem, L"", parameters,
		workingDirectory ? *workingDirectory : L"");
}

BrowserView *Explorerplusplus::GetView()
{
	return &m_view;
}

const BrowserView *Explorerplusplus::GetView() const
{
	return &m_view;
}

WindowStorageData Explorerplusplus::GetStorageData() const
{
	WINDOWPLACEMENT placement = {};
	placement.length = sizeof(placement);
	BOOL res = GetWindowPlacement(m_view.GetHWND(), &placement);
	CHECK(res);

	const auto *tabBar = GetActivePane()->GetTabBar();
	const auto &panelSizes = m_view.GetPanelSizes();

	return { .bounds = placement.rcNormalPosition,
		.showState = NativeShowStateToShowState(placement.showCmd),
		.tabs = tabBar->GetStorageData(),
		.selectedTab = tabBar->GetSelectedTabIndex(),
		.mainRebarInfo = m_view.GetMainRebarView()->GetStorageData(),
		.mainToolbarLayout = m_mainToolbar->GetLayoutForStorage(),
		.treeViewWidth = panelSizes.treeViewWidth,
		.displayWindowWidth = panelSizes.displayWindowWidth,
		.displayWindowHeight = panelSizes.displayWindowHeight };
}

void Explorerplusplus::TryClose()
{
	if (!ConfirmClose())
	{
		return;
	}

	Close();
}

bool Explorerplusplus::ConfirmClose()
{
	if (!m_config->confirmCloseTabs)
	{
		return true;
	}

	auto numTabs = GetActivePane()->GetTabBar()->GetNumTabs();

	if (numTabs == 1)
	{
		return true;
	}

	std::wstring message =
		fmt::format(fmt::runtime(m_resourceLoader->LoadString(IDS_CLOSE_ALL_TABS)),
			fmt::arg(L"num_tabs", numTabs));
	int response =
		MessageBox(m_view.GetHWND(), message.c_str(), AppInfo::NAME, MB_ICONINFORMATION | MB_YESNO);

	if (response == IDNO)
	{
		return false;
	}

	return true;
}

void Explorerplusplus::Close()
{
	if (GetLifecycleState() != LifecycleState::Main)
	{
		return;
	}

	BeginShutdown();

	// When the last tab is closed, the window will be destroyed.
	GetActiveTabBar()->CloseAllTabs();
}

void Explorerplusplus::BeginShutdown()
{
	if (GetLifecycleState() != LifecycleState::Main)
	{
		return;
	}

	SetLifecycleState(LifecycleState::WillClose);

	m_browserList->WillRemoveBrowser(this);

	// Past this point, the remaining tabs will be closed, which can cause other UI updates. There's
	// no need for that to be shown, however, since the window will be destroyed shortly afterwards.
	m_view.Hide();
}

concurrencpp::null_result Explorerplusplus::ScheduleFinishShutdown(WeakPtr<Explorerplusplus> self,
	Runtime *runtime)
{
	co_await concurrencpp::resume_on(runtime->GetUiThreadExecutor());

	if (!self)
	{
		co_return;
	}

	self->FinishShutdown();
}

void Explorerplusplus::FinishShutdown()
{
	SetLifecycleState(LifecycleState::Closing);
	m_browserList->RemoveBrowser(this);
	m_view.Destroy();

	// This call will destroy the object, so nothing should be done past this point.
	m_closedCallback(this);
}

BrowserCommandController *Explorerplusplus::GetCommandController()
{
	return &m_commandController;
}

void Explorerplusplus::OnActivated()
{
	// The window may be activated before the browser is added to the list. If that happens, there's
	// no need to make the call below (and doing so will trigger a DCHECK, in any case). The active
	// state will be checked when the browser is added to the list, so this will be handled there.
	if (m_browserList->MaybeGetById(GetId()))
	{
		m_browserList->SetLastActive(this);
	}
}

BrowserPane *Explorerplusplus::GetActivePane() const
{
	return m_browserPane.get();
}

TabBar *Explorerplusplus::GetActiveTabBar()
{
	return GetActivePane()->GetTabBar();
}

const TabBar *Explorerplusplus::GetActiveTabBar() const
{
	return GetActivePane()->GetTabBar();
}

ShellBrowser *Explorerplusplus::GetActiveShellBrowser()
{
	return GetActivePane()->GetTabBar()->GetSelectedTab().GetShellBrowser();
}

const ShellBrowser *Explorerplusplus::GetActiveShellBrowser() const
{
	return GetActivePane()->GetTabBar()->GetSelectedTab().GetShellBrowser();
}

void Explorerplusplus::NotifyTopLevelMenuShown()
{
	m_numTopLevelMenusActive++;

	if (m_numTopLevelMenusActive == 1)
	{
		m_statusBar->NotifyMenuLoopStarted();
	}
}

void Explorerplusplus::NotifyTopLevelMenuClosed()
{
	m_numTopLevelMenusActive--;
	CHECK_GE(m_numTopLevelMenusActive, 0);

	if (m_numTopLevelMenusActive == 0)
	{
		m_statusBar->NotifyMenuLoopEnded();
	}
	else
	{
		// In this case, a nested menu has been closed. The help text for that menu should be
		// cleared, since there's no reason for it to remain once the menu is gone.
		m_statusBar->SetMenuHelpText(L"");
	}
}

void Explorerplusplus::SetMenuHelpText(const std::wstring &text)
{
	m_statusBar->SetMenuHelpText(text);
}
