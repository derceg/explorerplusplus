// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "DirectoryWatcherFactoryImpl.h"
#include "PidlUpdaterImpl.h"
#include "ShellContext.h"
#include "ShellEnumeratorImpl.h"
#include "ShellLinkResolverImpl.h"
#include <concurrencpp/concurrencpp.h>
#include <memory>

struct Config;
class ShellWatcherManager;

class ShellContextImpl : public ShellContext
{
public:
	ShellContextImpl(const Config *config, ShellWatcherManager *shellWatcherManager,
		std::shared_ptr<concurrencpp::executor> uiThreadExecutor);

	// ShellContext
	ShellEnumerator *GetShellEnumerator() override;
	DirectoryWatcherFactory *GetDirectoryWatcherFactory() override;
	PidlUpdater *GetPidlUpdater() override;
	ShellLinkResolver *GetShellLinkResolver() override;

private:
	ShellEnumeratorImpl m_shellEnumerator;
	DirectoryWatcherFactoryImpl m_directoryWatcherFactory;
	PidlUpdaterImpl m_pidlUpdater;
	ShellLinkResolverImpl m_shellLinkResolver;
};
