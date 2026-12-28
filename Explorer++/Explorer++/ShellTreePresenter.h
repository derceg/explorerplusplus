// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellEntryCollection.h"
#include "ShellTreeViewAdapter.h"
#include <vector>

class AppServices;
class PidlAbsolute;
class ShellTreeViewV2;

// Manages a TreeView instance that contains a hierarchical set of shell folders.
class ShellTreePresenter
{
public:
	ShellTreePresenter(ShellTreeViewV2 *view, const std::vector<PidlAbsolute> &rootPidls,
		AppServices *appServices);

	const ShellTreeViewAdapter *GetAdaptorForTesting() const;

private:
	void SetUpRootNodes(const std::vector<PidlAbsolute> &rootPidls);

	ShellTreeViewV2 *const m_view;
	ShellEntryCollection m_shellEntryCollection;
	ShellTreeViewAdapter m_adapter;
};
