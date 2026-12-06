// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "AcceleratorManager.h"
#include "AppController.h"
#include "AppServices.h"
#include "ApplicationModel.h"
#include "BrowserList.h"
#include "BrowserWindowFactoryImpl.h"
#include "CommandLine.h"
#include "Config.h"
#include "DarkModeManagerImpl.h"
#include "DirectoryWatcherFactoryImpl.h"
#include "DriveModel.h"
#include "DriveWatcherImpl.h"
#include "EventWindow.h"
#include "FeatureList.h"
#include "FrequentLocationsModel.h"
#include "FrequentLocationsTracker.h"
#include "HistoryModel.h"
#include "HistoryTracker.h"
#include "IconFetcherImpl.h"
#include "ModelessDialogList.h"
#include "PlatformContextImpl.h"
#include "Plugins/PluginCommandManager.h"
#include "Plugins/PluginManager.h"
#include "Plugins/PluginMenuItemsRegistry.h"
#include "ProcessManager.h"
#include "Runtime.h"
#include "ShellBrowser/NavigationEvents.h"
#include "ShellBrowser/ShellBrowserEvents.h"
#include "ShellIconLoaderImpl.h"
#include "ShellNameParserImpl.h"
#include "ShellWatcherManager.h"
#include "TabEvents.h"
#include "TabList.h"
#include "TabRestorer.h"
#include "ThemeManager.h"
#include "WindowThemeManagerImpl.h"
#include "../Helper/CachedIcons.h"
#include "../Helper/ClipboardWatcherImpl.h"
#include "../Helper/FileActionHandlerImpl.h"
#include "../Helper/UniqueResources.h"
#include <boost/core/noncopyable.hpp>
#include <wil/resource.h>
#include <memory>
#include <vector>

class BookmarkTree;
class ColorRuleModel;
class ResourceLoader;
class ShellBrowserFactoryImpl;
struct WindowStorageData;

class App : private AppController, private boost::noncopyable
{
public:
	App(const CommandLine::Settings *commandLineSettings);
	~App();

	int Run();

private:
	// Represents the maximum number of icons that can be cached. This cache is shared between
	// various components in the application.
	static constexpr int MAX_CACHED_ICONS = 1000;

	static constexpr int MIN_COM_STA_THREADPOOL_SIZE = 5;

	static constexpr wchar_t PLUGIN_FOLDER_NAME[] = L"plugins";

	void OnBrowserRemoved();
	void SetUpSession();
	void LoadSettings(std::vector<WindowStorageData> &windows);
	void SaveSettings();
	void OnConfigLoaded();
	void SetUpLanguageResourceInstance();
	void SetUpAppServices();
	void InitializePlugins();
	bool IsModelessDialogMessage(MSG *msg);
	bool MaybeTranslateAccelerator(MSG *msg);

	// AppController
	SaveLocation GetSaveLocation() const override;
	void SetSaveLocation(SaveLocation saveLocation) override;
	void TryExit() override;
	void NotifySessionEnding() override;

	void OnWillRemoveBrowser();
	bool ConfirmExit();
	void Exit();
	void OnExitStarted();

	wil::unique_oleuninitialize_call m_oleCleanup;

	const CommandLine::Settings *const m_commandLineSettings;
	SaveLocation m_saveLocation = SaveLocation::Registry;
	AppServices m_appServices;
	PlatformContextImpl m_platformContext;
	Runtime m_runtime;
	EventWindow m_eventWindow;
	ClipboardWatcherImpl m_clipboardWatcher;
	FeatureList m_featureList;
	AcceleratorManager m_acceleratorManager;
	Config m_config;
	ShellWatcherManager m_shellWatcherManager;
	ShellNameParserImpl m_shellNameParser;
	DirectoryWatcherFactoryImpl m_directoryWatcherFactory;
	DarkModeManagerImpl m_darkModeManager;
	ThemeManager m_themeManager;
	WindowThemeManagerImpl m_windowThemeManager;
	CachedIcons m_cachedIcons;
	IconFetcherImpl m_iconFetcher;
	ShellIconLoaderImpl m_shellIconLoader;
	BrowserList m_browserList;
	std::unique_ptr<ShellBrowserFactoryImpl> m_shellBrowserFactory;
	std::unique_ptr<BrowserWindowFactoryImpl> m_browserWindowFactory;
	ModelessDialogList m_modelessDialogList;
	std::unique_ptr<BookmarkTree> m_bookmarkTree;
	std::unique_ptr<ColorRuleModel> m_colorRuleModel;
	Applications::ApplicationModel m_applicationModel;
	std::unique_ptr<ResourceLoader> m_resourceLoader;
	ProcessManager m_processManager;
	TabEvents m_tabEvents;
	ShellBrowserEvents m_shellBrowserEvents;
	NavigationEvents m_navigationEvents;
	TabList m_tabList;
	TabRestorer m_tabRestorer;

	HistoryModel m_historyModel;
	HistoryTracker m_historyTracker;

	FrequentLocationsModel m_frequentLocationsModel;
	FrequentLocationsTracker m_frequentLocationsTracker;

	DriveWatcherImpl m_driveWatcher;
	DriveModel m_driveModel;

	// This is used to provide undo support for some file operations.
	FileActionHandlerImpl m_fileActionHandler;

	// Plugins
	Plugins::PluginMenuItemsRegistry m_pluginMenuItemsRegistry;
	Plugins::PluginCommandManager m_pluginCommandManager;
	Plugins::PluginManager m_pluginManager;

	concurrencpp::timer m_saveSettingsTimer;

	unique_gdiplus_shutdown m_uniqueGdiplusShutdown;
	wil::unique_hmodule m_richEditLib;

	bool m_exitStarted = false;
};
