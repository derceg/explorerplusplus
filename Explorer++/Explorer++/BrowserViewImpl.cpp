// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserViewImpl.h"
#include "AddressBarView.h"
#include "AppController.h"
#include "AppInfo.h"
#include "AppServices.h"
#include "ApplicationToolbarView.h"
#include "Bookmarks/UI/Views/BookmarksToolbarView.h"
#include "BrowserCommandController.h"
#include "BrowserPane.h"
#include "BrowserPaneView.h"
#include "Config.h"
#include "DrivesToolbarView.h"
#include "FeatureList.h"
#include "FoldersPaneView.h"
#include "LabelEditHandler.h"
#include "MainRebarView.h"
#include "MainResource.h"
#include "MainToolbarView.h"
#include "MenuRanges.h"
#include "PlatformContext.h"
#include "Plugins/PluginCommandManager.h"
#include "ResourceLoader.h"
#include "Runtime.h"
#include "ShellBrowser/NavigationEvents.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellBrowserEvents.h"
#include "ShellBrowser/ShellBrowserView.h"
#include "ShellTreeViewV2.h"
#include "StatusBarView.h"
#include "TabBar.h"
#include "TabEvents.h"
#include "ThemeWindowTracker.h"
#include "WindowMenuView.h"
#include "../Helper/DpiCompatibility.h"
#include "../Helper/Helper.h"
#include "../Helper/LayoutHelper.h"
#include "../Helper/ProcessHelper.h"
#include "../Helper/WindowHelper.h"
#include "../Helper/WindowLayoutBatch.h"
#include <ranges>

BrowserViewImpl::BrowserViewImpl(Browser *browser, const RECT &bounds,
	const PanelSizes &layoutSizes, AppServices *appServices) :
	BrowserView(CreateBrowserWindow(bounds)),
	m_panelSizes(layoutSizes),
	m_subclass(GetHWND(), std::bind_front(&BrowserViewImpl::WndProc, this)),
	m_browser(browser),
	m_appController(appServices->GetAppController()),
	m_runtime(appServices->GetRuntime()),
	m_config(appServices->GetConfig()),
	m_windowThemeManager(appServices->GetWindowThemeManager()),
	m_pluginCommandManager(appServices->GetPluginCommandManager()),
	m_resourceLoader(appServices->GetResourceLoader())
{
	m_connections.push_back(m_browser->AddLifecycleStateChangedObserver(
		std::bind_front(&BrowserViewImpl::OnBrowserLifecycleStateChanged, this)));

	auto *tabEvents = appServices->GetTabEvents();
	m_connections.push_back(
		tabEvents->AddDeselectedObserver(std::bind_front(&BrowserViewImpl::OnTabDeselected, this),
			TabEventScope::ForBrowser(*m_browser)));
	m_connections.push_back(
		tabEvents->AddSelectedObserver(std::bind_front(&BrowserViewImpl::OnTabSelected, this),
			TabEventScope::ForBrowser(*m_browser), boost::signals2::at_front));

	SetUpWindowTitleListeners(tabEvents, appServices->GetShellBrowserEvents(),
		appServices->GetNavigationEvents());
	SetUpTabBarVisibilityListeners(tabEvents);
	SetUpLayoutListeners(tabEvents);

	// The window is registered as a drop target only so that the drag image will be consistently
	// shown when an item is being dragged. For the drag image to be shown, the relevant
	// IDropTargetHelper methods need to be called during the drag. To do that, the window under the
	// mouse needs to be registered as a drop target.
	//
	// Rather than having to register every window, the top-level window can simply be registered
	// instead. That way, it will act as a fallback if there isn't a more specific child window
	// registered.
	EnableDropTarget(this);

	CreateViews(appServices);
}

BrowserViewImpl::~BrowserViewImpl() = default;

HWND BrowserViewImpl::CreateBrowserWindow(const RECT &bounds)
{
	static bool browserWindowClassRegistered = false;

	if (!browserWindowClassRegistered)
	{
		auto res = RegisterBrowserWindowClass(GetModuleHandle(nullptr));
		CHECK(res);

		browserWindowClassRegistered = true;
	}

	HWND hwnd = CreateWindow(WINDOW_CLASS_NAME, AppInfo::NAME, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, GetModuleHandle(nullptr),
		nullptr);
	CHECK(hwnd);

	WINDOWPLACEMENT placement = {};
	placement.length = sizeof(placement);
	BOOL res = GetWindowPlacement(hwnd, &placement);
	CHECK(res);

	placement.showCmd = SW_HIDE;
	placement.rcNormalPosition = bounds;
	res = SetWindowPlacement(hwnd, &placement);
	CHECK(res);

	return hwnd;
}

ATOM BrowserViewImpl::RegisterBrowserWindowClass(HINSTANCE instance)
{
	WNDCLASSEX windowClass = {};
	windowClass.cbSize = sizeof(windowClass);
	windowClass.style = 0;
	windowClass.lpfnWndProc = DefWindowProc;
	windowClass.cbClsExtra = 0;
	windowClass.cbWndExtra = 0;
	windowClass.hInstance = instance;
	windowClass.hIcon = static_cast<HICON>(LoadImage(instance, MAKEINTRESOURCE(IDI_MAIN),
		IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR));
	windowClass.hIconSm = static_cast<HICON>(LoadImage(instance, MAKEINTRESOURCE(IDI_MAIN),
		IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
	windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
	windowClass.hbrBackground = nullptr;
	windowClass.lpszMenuName = nullptr;
	windowClass.lpszClassName = WINDOW_CLASS_NAME;
	return RegisterClassEx(&windowClass);
}

void BrowserViewImpl::SetUpWindowTitleListeners(TabEvents *tabEvents,
	ShellBrowserEvents *shellBrowserEvents, NavigationEvents *navigationEvents)
{
	m_connections.push_back(
		tabEvents->AddSelectedObserver(std::bind(&BrowserViewImpl::UpdateWindowText, this),
			TabEventScope::ForBrowser(*m_browser)));

	m_connections.push_back(shellBrowserEvents->AddDirectoryPropertiesChangedObserver(
		std::bind(&BrowserViewImpl::UpdateWindowText, this),
		NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(
		navigationEvents->AddCommittedObserver(std::bind(&BrowserViewImpl::UpdateWindowText, this),
			NavigationEventScope::ForActiveShellBrowser(*m_browser)));

	m_connections.push_back(m_config->showFullTitlePath.addObserver(
		std::bind(&BrowserViewImpl::UpdateWindowText, this)));
	m_connections.push_back(m_config->showUserNameInTitleBar.addObserver(
		std::bind(&BrowserViewImpl::UpdateWindowText, this)));
	m_connections.push_back(m_config->showPrivilegeLevelInTitleBar.addObserver(
		std::bind(&BrowserViewImpl::UpdateWindowText, this)));
}

void BrowserViewImpl::SetUpTabBarVisibilityListeners(TabEvents *tabEvents)
{
	m_connections.push_back(m_config->alwaysShowTabBar.addObserver(
		std::bind(&BrowserViewImpl::MaybeUpdateTabBarVisibility, this)));
	m_connections.push_back(tabEvents->AddCreatedObserver(
		std::bind(&BrowserViewImpl::MaybeUpdateTabBarVisibility, this),
		TabEventScope::ForBrowser(*m_browser)));
	m_connections.push_back(tabEvents->AddRemovedObserver(
		std::bind(&BrowserViewImpl::MaybeUpdateTabBarVisibility, this),
		TabEventScope::ForBrowser(*m_browser)));
}

void BrowserViewImpl::SetUpLayoutListeners(TabEvents *tabEvents)
{
	// When a tab is created, this call is needed in order to set the size and position of the tab's
	// listview control.
	m_connections.push_back(
		tabEvents->AddCreatedObserver(std::bind(&BrowserViewImpl::UpdateLayout, this),
			TabEventScope::ForBrowser(*m_browser), boost::signals2::at_front));

	m_connections.push_back(
		m_config->showFolders.addObserver(std::bind(&BrowserViewImpl::UpdateLayout, this)));
	m_connections.push_back(
		m_config->showDisplayWindow.addObserver(std::bind(&BrowserViewImpl::UpdateLayout, this)));
	m_connections.push_back(
		m_config->showStatusBar.addObserver(std::bind(&BrowserViewImpl::UpdateLayout, this)));
	m_connections.push_back(
		m_config->showTabBarAtBottom.addObserver(std::bind(&BrowserViewImpl::UpdateLayout, this)));
	m_connections.push_back(
		m_config->extendTabControl.addObserver(std::bind(&BrowserViewImpl::UpdateLayout, this)));
	m_connections.push_back(m_config->displayWindowVertical.addObserver(
		std::bind(&BrowserViewImpl::UpdateLayout, this)));
}

void BrowserViewImpl::CreateViews(AppServices *appServices)
{
	m_mainMenuView = std::make_unique<WindowMenuView>(GetHWND(), m_browser);

	CreateMainRebarAndChildren();

	m_foldersPaneView = std::make_unique<FoldersPaneView>(this, m_browser,
		appServices->GetThemeManager(), m_config, m_resourceLoader);
	m_foldersPaneView->SetResizeRequestedCallback(
		std::bind_front(&BrowserViewImpl::OnFoldersPaneResizeRequested, this));

	if (appServices->GetFeatureList()->IsEnabled(Feature::ShellTreeViewV2))
	{
		m_shellTreeView = std::make_unique<ShellTreeViewV2>(m_foldersPaneView.get(),
			appServices->GetPlatformContext()->GetKeyboardState(),
			[appServices](HWND hwnd, bool itemIsFile)
			{
				return LabelEditHandler::CreateForMainWindow(hwnd,
					appServices->GetAcceleratorManager(), itemIsFile);
			});

		m_foldersPaneView->SetTreeView(m_shellTreeView->GetHWND());
	}

	m_displayWindowView = std::make_unique<DisplayWindowView>(this, m_config);
	m_displayWindowView->SetResizeRequestedCallback(
		std::bind_front(&BrowserViewImpl::OnDisplayWindowResizeRequested, this));

	m_statusBarView = std::make_unique<StatusBarView>(this, m_config);
}

void BrowserViewImpl::CreateMainRebarAndChildren()
{
	m_mainRebarView = std::make_unique<MainRebarView>(this);
	m_mainToolbarView =
		std::make_unique<MainToolbarView>(m_mainRebarView.get(), m_browser, m_config);
	m_addressBarView = std::make_unique<AddressBarView>(m_mainRebarView.get(), m_runtime, m_config);
	m_bookmarksToolbarView =
		std::make_unique<BookmarksToolbarView>(m_mainRebarView.get(), m_browser, m_config);
	m_drivesToolbarView =
		std::make_unique<DrivesToolbarView>(m_mainRebarView.get(), m_browser, m_config);
	m_applicationToolbarView = std::make_unique<Applications::ApplicationToolbarView>(
		m_mainRebarView.get(), m_browser, m_config);
}

void BrowserViewImpl::OnFoldersPaneResizeRequested(int updatedWidth)
{
	m_panelSizes.treeViewWidth = updatedWidth;

	UpdateLayout();
}

void BrowserViewImpl::OnDisplayWindowResizeRequested(DisplayWindowView::ResizeDimension dimension,
	int updatedSize)
{
	if (dimension == DisplayWindowView::ResizeDimension::Width)
	{
		m_panelSizes.displayWindowWidth = updatedSize;
	}
	else
	{
		m_panelSizes.displayWindowHeight = updatedSize;
	}

	UpdateLayout();
}

void BrowserViewImpl::MaybeUpdateTabBarVisibility()
{
	if (!m_config->alwaysShowTabBar.get()
		&& (m_browser->GetActivePane()->GetTabBar()->GetNumTabs() == 1))
	{
		HideTabBar();
	}
	else
	{
		ShowTabBar();
	}
}

void BrowserViewImpl::ShowTabBar()
{
	m_showTabBar = true;
	UpdateLayout();
}

void BrowserViewImpl::HideTabBar()
{
	m_showTabBar = false;
	UpdateLayout();
}

MenuView *BrowserViewImpl::GetMainMenuView() const
{
	return m_mainMenuView.get();
}

MainRebarView *BrowserViewImpl::GetMainRebarView() const
{
	return m_mainRebarView.get();
}

MainToolbarView *BrowserViewImpl::GetMainToolbarView() const
{
	return m_mainToolbarView.get();
}

AddressBarView *BrowserViewImpl::GetAddressBarView() const
{
	return m_addressBarView.get();
}

BookmarksToolbarView *BrowserViewImpl::GetBookmarksToolbarView() const
{
	return m_bookmarksToolbarView.get();
}

DrivesToolbarView *BrowserViewImpl::GetDrivesToolbarView() const
{
	return m_drivesToolbarView.get();
}

Applications::ApplicationToolbarView *BrowserViewImpl::GetApplicationToolbarView() const
{
	return m_applicationToolbarView.get();
}

FoldersPaneView *BrowserViewImpl::GetFoldersPaneView() const
{
	return m_foldersPaneView.get();
}

ShellTreeViewV2 *BrowserViewImpl::GetShellTreeView() const
{
	return m_shellTreeView.get();
}

DisplayWindowView *BrowserViewImpl::GetDisplayWindowView() const
{
	return m_displayWindowView.get();
}

StatusBarView *BrowserViewImpl::GetStatusBarView() const
{
	return m_statusBarView.get();
}

LRESULT BrowserViewImpl::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_ACTIVATE:
		if (OnActivate(LOWORD(wParam), HIWORD(wParam)))
		{
			return 0;
		}
		break;

	case WM_SIZE:
		OnSize(static_cast<UINT>(wParam));
		return 0;

	case WM_COMMAND:
		if (lParam == 0 && HIWORD(wParam) == 1)
		{
			HandleAccelerator(LOWORD(wParam));
			return 0;
		}
		break;

	case WM_APPCOMMAND:
		if (auto command = MaybeGetCommandForAppCommand(GET_APPCOMMAND_LPARAM(lParam)))
		{
			m_browser->GetCommandController()->ExecuteCommand(*command,
				DetermineOpenDisposition(false));
			return true;
		}
		break;

	case WM_DPICHANGED:
		OnDpiChanged(reinterpret_cast<RECT *>(lParam));
		return 0;

	// COM calls (such as IDropTarget::DragEnter) can result in a call being made to PeekMessage().
	// That method will then dispatch non-queued messages, with WM_CLOSE being one such message.
	//
	// That's an issue, as it means if a WM_CLOSE message is in the message queue when a COM method
	// is called, the WM_CLOSE message could be processed, the main window destroyed and BrowserImpl
	// instance deleted, all within the call to the COM method. Once the COM method returns, the
	// application isn't going to be in a valid state and will crash.
	//
	// PeekMessage() won't, however, dispatch posted (i.e. queued) messages. So the message that's
	// posted here will only be processed in the normal message loop. If a COM modal loop is
	// running, the message won't be processed until that modal loop ends and the normal message
	// loop resumes.
	case WM_CLOSE:
		PostMessage(hwnd, WM_APP_CLOSE, 0, 0);
		return 0;

	case WM_APP_CLOSE:
		m_browser->TryClose();
		break;

	case WM_ENDSESSION:
		if (wParam)
		{
			m_appController->NotifySessionEnding();
		}
		return 0;
	}

	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

bool BrowserViewImpl::OnActivate(int activationState, bool minimized)
{
	if (activationState == WA_INACTIVE || minimized)
	{
		return false;
	}

	m_browser->OnActivated();

	SetFocusTo(m_lastFocusedTarget);

	return true;
}

void BrowserViewImpl::OnSize(UINT state)
{
	if (state == SIZE_MINIMIZED)
	{
		// There's no need to update the layout when the window is being minimized.
		return;
	}

	UpdateLayout();
}

concurrencpp::null_result BrowserViewImpl::ScheduleUpdateLayout(WeakPtr<BrowserViewImpl> weakSelf)
{
	auto *runtime = weakSelf->m_runtime;

	// This function is designed to be called from the UI thread and the call here will also resume
	// on the UI thread. Rather than immediately resuming, however, this call will result in a
	// message being posted. Therefore, this function will only resume once the message has been
	// processed.
	co_await concurrencpp::resume_on(runtime->GetUiThreadExecutor());

	if (!weakSelf || !weakSelf->m_layoutRequired)
	{
		co_return;
	}

	weakSelf->UpdateLayout();
}

void BrowserViewImpl::UpdateLayout()
{
	m_layoutRequired = false;

	if (m_browser->GetLifecycleState() != Browser::LifecycleState::Main)
	{
		return;
	}

#if DCHECK_IS_ON()
	// When updating the size of a control below (e.g. the main rebar control), it's possible that
	// another layout may be requested. That layout, however, shouldn't occur in the middle of an
	// existing layout operation, but should instead be scheduled to run at a future point.
	DCHECK(!m_performingLayout);
	m_performingLayout = true;
	auto resetPerformingLayout = wil::scope_exit([this]() { m_performingLayout = false; });
#endif

	auto panelLayout = DeterminePanelLayout();

	WindowLayoutBatch batch;

	batch.SetBounds(m_mainRebarView->GetHWND(), panelLayout.mainRebar);
	batch.SetVisible(m_mainRebarView->GetHWND(), true);

	batch.PlaceOrHide(m_foldersPaneView->GetHWND(), panelLayout.foldersPane);
	batch.PlaceOrHide(m_browser->GetActivePane()->GetView()->GetTabBarBackingView()->GetHWND(),
		panelLayout.tabBarBacking);
	batch.PlaceOrHide(m_displayWindowView->GetHWND(), panelLayout.displayWindow);
	batch.PlaceOrHide(m_statusBarView->GetHWND(), panelLayout.statusBar);

	auto *tabBar = m_browser->GetActivePane()->GetTabBar();

	for (auto &tab : tabBar->GetAllTabs() | std::views::values)
	{
		batch.SetBounds(tab->GetShellBrowser()->GetView()->GetHWND(), panelLayout.tabContent);
	}

	batch.Apply();

	auto res = RedrawWindow(GetHWND(), nullptr, nullptr, RDW_ALLCHILDREN | RDW_UPDATENOW);
	CHECK(res);
}

BrowserViewImpl::PanelLayout BrowserViewImpl::DeterminePanelLayout()
{
	auto browserClientBounds = GetClientBounds();

	LayoutRect layoutRect(browserClientBounds);
	PanelLayout layout = {};

	auto &dpiCompatibility = DpiCompatibility::GetInstance();

	int maxTreeWidth =
		static_cast<int>(TREEVIEW_MAXIMUM_WIDTH_PERCENTAGE * browserClientBounds.GetWidth());
	int minTreeWidth =
		std::min(dpiCompatibility.ScaleValue(m_foldersPaneView->GetHWND(), TREEVIEW_MINIMUM_WIDTH),
			maxTreeWidth);
	m_panelSizes.treeViewWidth = std::clamp(m_panelSizes.treeViewWidth, minTreeWidth, maxTreeWidth);

	m_panelSizes.displayWindowWidth = std::max(m_panelSizes.displayWindowWidth,
		dpiCompatibility.ScaleValue(m_displayWindowView->GetHWND(), DISPLAY_WINDOW_MINIMUM_WIDTH));
	m_panelSizes.displayWindowHeight = std::max(m_panelSizes.displayWindowHeight,
		dpiCompatibility.ScaleValue(m_displayWindowView->GetHWND(), DISPLAY_WINDOW_MINIMUM_HEIGHT));

	layout.mainRebar = layoutRect.TakeTop(m_mainRebarView->GetHeight());

	if (m_config->showStatusBar.get())
	{
		auto statusBarBounds = m_statusBarView->GetBounds();
		layout.statusBar = layoutRect.TakeBottom(statusBarBounds.GetHeight());
	}

	if (m_config->showDisplayWindow.get() && !m_config->displayWindowVertical.get())
	{
		layout.displayWindow = layoutRect.TakeBottom(m_panelSizes.displayWindowHeight);
	}

	int tabStripHeight =
		m_browser->GetActivePane()->GetView()->GetTabBarView()->GetTabStripHeight();

	if (m_showTabBar && m_config->extendTabControl.get())
	{
		if (m_config->showTabBarAtBottom.get())
		{
			layout.tabBarBacking = layoutRect.TakeBottom(tabStripHeight);
		}
		else
		{
			layout.tabBarBacking = layoutRect.TakeTop(tabStripHeight);
		}
	}

	if (m_config->showFolders.get())
	{
		layout.foldersPane = layoutRect.TakeLeft(m_panelSizes.treeViewWidth);
	}

	if (m_config->showDisplayWindow.get() && m_config->displayWindowVertical.get())
	{
		layout.displayWindow = layoutRect.TakeRight(m_panelSizes.displayWindowWidth);
	}

	if (m_showTabBar && !m_config->extendTabControl.get())
	{
		if (m_config->showTabBarAtBottom.get())
		{
			layout.tabBarBacking = layoutRect.TakeBottom(tabStripHeight);
		}
		else
		{
			layout.tabBarBacking = layoutRect.TakeTop(tabStripHeight);
		}
	}

	layout.tabContent = layoutRect.GetRemaining();

	return layout;
}

void BrowserViewImpl::HandleAccelerator(UINT id)
{
	if (id >= ACCELERATOR_PLUGIN_START_ID && id < ACCELERATOR_PLUGIN_END_ID)
	{
		m_pluginCommandManager->onAcceleratorPressed(id);
		return;
	}

	m_browser->GetCommandController()->ExecuteCommand(id);
}

std::optional<int> BrowserViewImpl::MaybeGetCommandForAppCommand(UINT appCommand)
{
	switch (appCommand)
	{
	case APPCOMMAND_BROWSER_BACKWARD:
		return IDM_GO_BACK;

	case APPCOMMAND_BROWSER_FORWARD:
		return IDM_GO_FORWARD;

	case APPCOMMAND_BROWSER_HOME:
		return IDA_HOME;

	case APPCOMMAND_BROWSER_FAVORITES:
		return IDM_BOOKMARKS_MANAGE_BOOKMARKS;

	case APPCOMMAND_BROWSER_REFRESH:
		return IDM_VIEW_REFRESH;

	case APPCOMMAND_BROWSER_SEARCH:
		return IDM_TOOLS_SEARCH;

	case APPCOMMAND_CLOSE:
		return IDM_FILE_CLOSETAB;

	case APPCOMMAND_CUT:
		return IDM_EDIT_CUT;

	case APPCOMMAND_COPY:
		return IDM_EDIT_COPY;

	case APPCOMMAND_HELP:
		return IDM_HELP_ONLINE_DOCUMENTATION;

	case APPCOMMAND_NEW:
		return IDM_FILE_NEWTAB;

	case APPCOMMAND_PASTE:
		return IDM_EDIT_PASTE;

	case APPCOMMAND_UNDO:
		return IDM_EDIT_UNDO;
	}

	return std::nullopt;
}

void BrowserViewImpl::OnDpiChanged(const RECT *updatedWindowRect)
{
	SetWindowPos(GetHWND(), nullptr, updatedWindowRect->left, updatedWindowRect->top,
		GetRectWidth(updatedWindowRect), GetRectHeight(updatedWindowRect),
		SWP_NOZORDER | SWP_NOACTIVATE);
}

void BrowserViewImpl::OnBrowserLifecycleStateChanged(Browser::LifecycleState updatedState)
{
	if (updatedState == Browser::LifecycleState::Main)
	{
		m_themeWindowTracker =
			std::make_unique<ThemeWindowTracker>(GetHWND(), m_windowThemeManager);

		UpdateWindowText();
		UpdateLayout();
	}
}

void BrowserViewImpl::UpdateWindowText()
{
	if (m_browser->GetLifecycleState() != Browser::LifecycleState::Main)
	{
		return;
	}

	const Tab &tab = m_browser->GetActiveTabBar()->GetSelectedTab();
	const auto &pidl = tab.GetShellBrowser()->GetDirectory();

	std::wstring folderDisplayName;

	if (m_config->showFullTitlePath.get() && DoesItemHaveAttributes(pidl.Raw(), SFGAO_FILESYSTEM))
	{
		GetDisplayName(pidl.Raw(), SHGDN_FORPARSING, folderDisplayName);
	}
	else
	{
		GetDisplayName(pidl.Raw(), SHGDN_NORMAL, folderDisplayName);
	}

	std::wstring title = std::format(L"{} - {}", folderDisplayName, AppInfo::NAME);

	if (m_config->showUserNameInTitleBar.get() || m_config->showPrivilegeLevelInTitleBar.get())
	{
		title += L" [";
	}

	if (m_config->showUserNameInTitleBar.get())
	{
		TCHAR owner[512];
		GetProcessOwner(GetCurrentProcessId(), owner, std::size(owner));

		title += owner;
	}

	if (m_config->showPrivilegeLevelInTitleBar.get())
	{
		std::wstring privilegeLevel;

		if (CheckGroupMembership(GroupType::Administrators))
		{
			privilegeLevel = m_resourceLoader->LoadString(IDS_PRIVILEGE_LEVEL_ADMINISTRATORS);
		}
		else if (CheckGroupMembership(GroupType::PowerUsers))
		{
			privilegeLevel = m_resourceLoader->LoadString(IDS_PRIVILEGE_LEVEL_POWER_USERS);
		}
		else if (CheckGroupMembership(GroupType::Users))
		{
			privilegeLevel = m_resourceLoader->LoadString(IDS_PRIVILEGE_LEVEL_USERS);
		}
		else if (CheckGroupMembership(GroupType::UsersRestricted))
		{
			privilegeLevel = m_resourceLoader->LoadString(IDS_PRIVILEGE_LEVEL_USERS_RESTRICTED);
		}

		if (m_config->showUserNameInTitleBar.get())
		{
			title += L" - ";
		}

		title += privilegeLevel;
	}

	if (m_config->showUserNameInTitleBar.get() || m_config->showPrivilegeLevelInTitleBar.get())
	{
		title += L"]";
	}

	SetWindowText(GetHWND(), title.c_str());
}

void BrowserViewImpl::OnTabDeselected(Tab &tab)
{
	SaveStateToTab(tab);
}

void BrowserViewImpl::OnTabSelected(const Tab &tab, const Tab *optPreviousTab)
{
	if (optPreviousTab)
	{
		optPreviousTab->GetShellBrowser()->GetView()->Hide();
	}

	tab.GetShellBrowser()->GetView()->Show();
	RestoreStateFromTab(tab);
}

void BrowserViewImpl::SaveStateToTab(Tab &tab)
{
	auto target =
		m_addressBarView->ContainsFocus() ? FocusTarget::AddressBar : FocusTarget::ListView;
	tab.GetUserData()->Set(target);
}

void BrowserViewImpl::RestoreStateFromTab(const Tab &tab)
{
	auto *target = tab.GetUserData()->MaybeGet<FocusTarget>();
	SetFocusTo(target ? *target : FocusTarget::ListView);
}

void BrowserViewImpl::SetFocusTo(FocusTarget target)
{
	if (m_browser->GetLifecycleState() != Browser::LifecycleState::Main)
	{
		return;
	}

	ViewBase *targetView = m_browser->GetActiveShellBrowser()->GetView();

	switch (target)
	{
	case BrowserViewImpl::FocusTarget::AddressBar:
		if (m_addressBarView->IsVisibleInWindow())
		{
			targetView = m_addressBarView.get();
		}
		break;

	case BrowserViewImpl::FocusTarget::TreeView:
		if (m_foldersPaneView->IsVisibleInWindow())
		{
			targetView = m_foldersPaneView.get();
		}
		break;

	case BrowserViewImpl::FocusTarget::ListView:
		// This case is already handled above.
		break;
	}

	if (!targetView->ContainsFocus())
	{
		targetView->Focus();
	}
}

void BrowserViewImpl::Show(WindowShowState showState)
{
	ShowWindow(GetHWND(), ShowStateToNativeShowState(showState));
	UpdateWindow(GetHWND());

	m_browser->GetActiveShellBrowser()->GetView()->Focus();
}

bool BrowserViewImpl::IsActive() const
{
	return GetActiveWindow() == GetHWND();
}

void BrowserViewImpl::Activate()
{
	BringWindowToForeground(GetHWND());
}

void BrowserViewImpl::RedrawMenuBar()
{
	auto res = DrawMenuBar(GetHWND());
	CHECK(res);
}

const BrowserViewImpl::PanelSizes &BrowserViewImpl::GetPanelSizes() const
{
	return m_panelSizes;
}

// This is used for both Tab/Shift+Tab and F6/Shift+F6. While IsDialogMessage() could be used to
// handle Tab/Shift+Tab, the key combinations in this case are synonyms for each other. Since
// F6/Shift+F6 would need to be handled manually anyway, handling both with the same function
// ensures that they have identical behavior.
void BrowserViewImpl::FocusNextWindow(FocusChangeDirection direction)
{
	HWND focus = GetFocus();
	HWND initialControl;

	// The focus should always be on one of the child windows, but this function should still set
	// the focus even if there is no current focus or the focus is on the parent.
	//
	// GetNextDlgTabItem() may fail if the initial control is NULL or the parent window, so that
	// situation is prevented here.
	if (focus && IsChild(GetHWND(), focus))
	{
		initialControl = focus;
	}
	else
	{
		initialControl = GetWindow(GetHWND(), GW_CHILD);
	}

	HWND nextWindow =
		GetNextDlgTabItem(GetHWND(), initialControl, direction == FocusChangeDirection::Previous);
	DCHECK(nextWindow);

	if (nextWindow)
	{
		SetFocus(nextWindow);
	}
}

void BrowserViewImpl::OnTargetFocused(FocusTarget target)
{
	m_lastFocusedTarget = target;
}

void BrowserViewImpl::InvalidateLayout()
{
	if (m_layoutRequired)
	{
		return;
	}

	m_layoutRequired = true;
	ScheduleUpdateLayout(m_weakPtrFactory.GetWeakPtr());
}

// Note that, as described above, this window is registered as a drop target only so that drag
// images are shown consistently. Dropping items isn't supported at all.
DWORD BrowserViewImpl::DragEnter(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect)
{
	UNREFERENCED_PARAMETER(dataObject);
	UNREFERENCED_PARAMETER(keyState);
	UNREFERENCED_PARAMETER(pt);
	UNREFERENCED_PARAMETER(effect);

	return DROPEFFECT_NONE;
}

DWORD BrowserViewImpl::DragOver(DWORD keyState, POINT pt, DWORD effect)
{
	UNREFERENCED_PARAMETER(keyState);
	UNREFERENCED_PARAMETER(pt);
	UNREFERENCED_PARAMETER(effect);

	return DROPEFFECT_NONE;
}

void BrowserViewImpl::DragLeave()
{
}

DWORD BrowserViewImpl::Drop(IDataObject *dataObject, DWORD keyState, POINT pt, DWORD effect)
{
	UNREFERENCED_PARAMETER(dataObject);
	UNREFERENCED_PARAMETER(keyState);
	UNREFERENCED_PARAMETER(pt);
	UNREFERENCED_PARAMETER(effect);

	return DROPEFFECT_NONE;
}
