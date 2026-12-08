// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "ShellContextImpl.h"

ShellContextImpl::ShellContextImpl(const Config *config, ShellWatcherManager *shellWatcherManager,
	std::shared_ptr<concurrencpp::executor> uiThreadExecutor) :
	m_directoryWatcherFactory(config, shellWatcherManager, uiThreadExecutor)
{
}

ShellEnumerator *ShellContextImpl::GetShellEnumerator()
{
	return &m_shellEnumerator;
}

DirectoryWatcherFactory *ShellContextImpl::GetDirectoryWatcherFactory()
{
	return &m_directoryWatcherFactory;
}

PidlUpdater *ShellContextImpl::GetPidlUpdater()
{
	return &m_pidlUpdater;
}

ShellLinkResolver *ShellContextImpl::GetShellLinkResolver()
{
	return &m_shellLinkResolver;
}
