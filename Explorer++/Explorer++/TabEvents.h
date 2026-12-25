// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "EventScope.h"
#include "Tab.h"
#include "../Helper/SignalHelper.h"
#include <boost/core/noncopyable.hpp>
#include <boost/signals2.hpp>

using TabEventScope = EventScope<EventScopeMinimumLevel::Browser>;

// When there are multiple browser windows, subscribing to tab events globally becomes more
// difficult. For example, to be notified of tab events in all windows, a class would have to
// subscribe both to tab events in a window, as well as window creation events (to allow
// subscription to tab events in the new window).
//
// It is possible to invert this dependency, so that the tab owner notifies a class whenever a
// particular event occurs. However, that flips the usual dependency relationship.
//
// This class acts as an intermediate. It means that a tab owner can indicate that some event
// occurred, without having an explicit dependency on a subscriber.
//
// It also means that a subscriber can be notified when a tab event happens, without having to know
// exactly where that event came from.
//
// This class is designed to outlive any individual tab. It's up to the owner to ensure that the
// instance is created before any tabs are created and destroyed after all tabs have been closed.
class TabEvents : private boost::noncopyable
{
public:
	using CreatedSignal = boost::signals2::signal<void(Tab &tab)>;

	using DeselectedSignal = boost::signals2::signal<void(Tab &tab)>;

	// Note that, when the first tab is selected, there won't be any previously selected tab and
	// optPreviousTab will be null.
	using SelectedSignal = boost::signals2::signal<void(Tab &tab, Tab *optPreviousTab)>;

	using MovedSignal = boost::signals2::signal<void(Tab &tab, int fromIndex, int toIndex)>;
	using PreRemovalSignal = boost::signals2::signal<void(const Tab &tab, int index)>;
	using RemovedSignal = boost::signals2::signal<void(const Tab &tab)>;

	using UpdatedSignal = boost::signals2::signal<void(Tab &tab, Tab::PropertyType propertyType)>;

	boost::signals2::connection AddCreatedObserver(const CreatedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);
	boost::signals2::connection AddDeselectedObserver(const DeselectedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);
	boost::signals2::connection AddSelectedObserver(const SelectedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);
	boost::signals2::connection AddMovedObserver(const MovedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);
	boost::signals2::connection AddPreRemovalObserver(const PreRemovalSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);
	boost::signals2::connection AddRemovedObserver(const RemovedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);

	boost::signals2::connection AddUpdatedObserver(const UpdatedSignal::slot_type &observer,
		const TabEventScope &scope,
		boost::signals2::connect_position position = boost::signals2::at_back,
		SlotGroup slotGroup = SlotGroup::Default);

	void NotifyCreated(Tab &tab);
	void NotifyDeselected(Tab &tab);
	void NotifySelected(Tab &tab, Tab *optPreviousTab);
	void NotifyMoved(Tab &tab, int fromIndex, int toIndex);
	void NotifyPreRemoval(const Tab &tab, int index);
	void NotifyRemoved(const Tab &tab);

	void NotifyUpdated(Tab &tab, Tab::PropertyType propertyType);

private:
	template <typename Observer>
	static auto MakeFilteredObserver(Observer &&observer, const TabEventScope &scope)
	{
		return [observer = std::forward<Observer>(observer),
				   scope]<typename TabRef, typename... Args>(TabRef &&tab, Args &&...args)
			requires std::same_as<std::remove_cvref_t<TabRef>, Tab>
		{
			if (!scope.DoesEventSourceMatch(tab))
			{
				return;
			}

			observer(std::forward<TabRef>(tab), std::forward<Args>(args)...);
		};
	}

	CreatedSignal m_createdSignal;
	DeselectedSignal m_deselectedSignal;
	SelectedSignal m_selectedSignal;
	MovedSignal m_movedSignal;
	PreRemovalSignal m_preRemovalSignal;
	RemovedSignal m_removedSignal;

	UpdatedSignal m_updatedSignal;
};
