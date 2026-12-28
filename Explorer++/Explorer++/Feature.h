// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

enum class Feature
{
	DualPane,
	Plugins,

	// When enabled, the quick access folder in the treeview will be automatically updated.
	AutomaticQuickAccessUpdates,

	// When enabled, the application will allow multiple windows to be created and restored in each
	// session, rather than just a single window.
	MultipleWindowsPerSession,

	// When enabled, directory enumeration will be performed on a background thread, rather than the
	// main thread.
	BackgroundThreadEnumeration,

	// When enabled, the treeview will be managed by ShellTreePresenter, rather than ShellTreeView.
	ShellTreeViewV2
};
