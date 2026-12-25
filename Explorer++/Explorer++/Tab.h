// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "../Helper/UserDataStore.h"
#include "../Helper/WeakPtrFactory.h"
#include <boost/core/noncopyable.hpp>
#include <memory>

class Browser;
class ShellBrowser;
class ShellBrowserImpl;
class TabBar;
class TabEvents;
struct TabStorageData;

class Tab : private boost::noncopyable
{
public:
	enum class PropertyType
	{
		Name,
		LockState
	};

	enum class LockState
	{
		// The tab isn't locked; it can be navigated freely and closed.
		NotLocked,

		// The tab is locked. It can be navigated freely, but not closed.
		Locked,

		// Both the tab and address are locked. The tab can't be navigated or closed. All
		// navigations will proceed in a new tab.
		AddressLocked
	};

	struct InitialData
	{
		bool useCustomName = false;
		std::wstring customName;
		LockState lockState = LockState::NotLocked;
	};

	Tab(std::unique_ptr<ShellBrowser> shellBrowser, Browser *browser, TabBar *tabBar,
		TabEvents *tabEvents);
	Tab(std::unique_ptr<ShellBrowser> shellBrowser, Browser *browser, TabBar *tabBar,
		TabEvents *tabEvents, const InitialData &initialData);
	~Tab();

	int GetId() const;

	ShellBrowser *GetShellBrowser() const;
	ShellBrowserImpl *GetShellBrowserImpl() const;

	Browser *GetBrowser() const;
	TabBar *GetTabBar() const;

	std::wstring GetName() const;
	bool GetUseCustomName() const;
	void SetCustomName(const std::wstring &name);
	void ClearCustomName();

	LockState GetLockState() const;
	void SetLockState(LockState lockState);

	// Returns true if the tab is locked, or address locked.
	bool IsLocked() const;

	UserDataStore *GetUserData();
	const UserDataStore *GetUserData() const;

	TabStorageData GetStorageData() const;

	WeakPtr<Tab> GetWeakPtr();

	/* Although each tab manages its
	own columns, it does not know
	about any column defaults.
	Therefore, it makes more sense
	for this setting to remain here. */
	// BOOL	bUsingDefaultColumns;

private:
	enum class NotificationMode
	{
		DontNotify,
		Notify
	};

	void ApplyLockState(LockState lockState, NotificationMode notificationMode);

	static inline int idCounter = 1;
	const int m_id;

	const std::unique_ptr<ShellBrowser> m_shellBrowser;
	ShellBrowserImpl *const m_shellBrowserImpl;

	Browser *const m_browser;
	TabBar *const m_tabBar;
	TabEvents *const m_tabEvents;

	bool m_useCustomName;
	std::wstring m_customName;
	LockState m_lockState;

	// Allows callers to store arbitrary data on the Tab object, with the data persisting for the
	// lifetime of the tab.
	UserDataStore m_userData;

	WeakPtrFactory<Tab> m_weakPtrFactory{ this };
};
