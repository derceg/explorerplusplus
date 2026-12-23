// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "../Helper/SignalWrapper.h"
#include <boost/multi_index/hashed_index.hpp>
#include <boost/multi_index/mem_fun.hpp>
#include <boost/multi_index/ordered_index.hpp>
#include <boost/multi_index/tag.hpp>
#include <boost/multi_index_container.hpp>
#include <concurrencpp/concurrencpp.h>
#include <chrono>

class Browser;

// Maintains an unordered list of top-level browser windows. The last active browser window can also
// be retrieved.
class BrowserList
{
public:
	// Note that the browser window should be in a fully constructed state when passed to both of
	// these functions. That is, AddBrowser() shouldn't be called until the window is completely
	// constructed and RemoveBrowser() should be called before the window destruction begins.
	void AddBrowser(Browser *browser);
	void RemoveBrowser(Browser *browser);

	void WillRemoveBrowser(Browser *browser);

	concurrencpp::generator<Browser *> GetList() const;
	Browser *MaybeGetById(int id) const;
	Browser *GetLastActive() const;
	void SetLastActive(Browser *browser);
	size_t GetSize() const;
	bool IsEmpty() const;

	// Signals
	SignalWrapper<BrowserList, void(Browser *browser)> browserAddedSignal;
	SignalWrapper<BrowserList, void(Browser *browser)> willRemoveBrowserSignal;
	SignalWrapper<BrowserList, void(Browser *browser)> browserRemovedSignal;

private:
	class BrowserData
	{
	public:
		using Clock = std::chrono::steady_clock;

		BrowserData(Browser *browser);

		const Browser *GetBrowser() const;
		Browser *GetMutableBrowser() const;
		Clock::time_point GetLastActiveTime() const;
		void UpdateLastActiveTime();

	private:
		Browser *const m_browser;
		Clock::time_point m_lastActiveTime;
	};

	struct ByBrowser
	{
	};

	struct ById
	{
	};

	struct ByActiveTime
	{
	};

	struct BrowserIdExtractor
	{
		using result_type = int;
		result_type operator()(const BrowserData &browserData) const;
	};

	// clang-format off
	using BrowserListContainer = boost::multi_index_container<BrowserData,
		boost::multi_index::indexed_by<
			// A non-sorted index of unique browsers.
			boost::multi_index::hashed_unique<
				boost::multi_index::tag<ByBrowser>,
				boost::multi_index::const_mem_fun<BrowserData, const Browser *, &BrowserData::GetBrowser>
			>,
			// A non-sorted index of browsers, based on their unique ID.
			boost::multi_index::hashed_unique<
				boost::multi_index::tag<ById>,
				BrowserIdExtractor
			>,
			// An index of browsers, sorted in descending order of the last active time (i.e. most
			// recently activated first).
			boost::multi_index::ordered_non_unique<
				boost::multi_index::tag<ByActiveTime>,
				boost::multi_index::const_mem_fun<BrowserData, BrowserData::Clock::time_point,
					&BrowserData::GetLastActiveTime>,
				std::greater<BrowserData::Clock::time_point>
			>
		>
	>;
	// clang-format on

	BrowserListContainer m_browsers;
};
