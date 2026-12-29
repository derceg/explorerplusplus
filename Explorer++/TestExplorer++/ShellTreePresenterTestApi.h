// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

class PidlAbsolute;
class ShellEntry;
class ShellTreePresenter;
class ShellTreeViewAdapter;
class TreeViewDelegate;

class ShellTreePresenterTestApi
{
public:
	ShellTreePresenterTestApi(ShellTreePresenter *presenter);

	ShellEntry *GetShellEntryForPidl(const PidlAbsolute &pidl) const;
	const PidlAbsolute &GetSelectedPidl() const;
	TreeViewDelegate *GetDelegate();
	ShellTreeViewAdapter *GetAdaptor();
	const ShellTreeViewAdapter *GetAdaptor() const;

private:
	ShellTreePresenter *const m_presenter;
};
