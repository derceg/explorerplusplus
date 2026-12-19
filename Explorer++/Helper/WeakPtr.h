// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "WeakState.h"
#include <concepts>
#include <memory>

template <class T>
class WeakPtrFactory;

// This class is designed to be used from a single thread only, since it has no way of guaranteeing
// that the wrapped object will stay alive. In the intended use case, where an object is created and
// deleted on a single thread, checking whether the object is live on that thread is safe.
template <class T>
class WeakPtr
{
public:
	WeakPtr() = default;

	template <class U>
		requires std::convertible_to<U *, T *>
	WeakPtr(const WeakPtr<U> &other) : m_ptr(other.m_ptr), m_state(other.m_state)
	{
	}

	T *Get() const
	{
		return m_state && m_state->IsValid() ? m_ptr : nullptr;
	}

	T *operator->() const
	{
		return CheckedGet();
	}

	T &operator*() const
	{
		return *CheckedGet();
	}

	explicit operator bool() const
	{
		return Get() != nullptr;
	}

	void Reset()
	{
		m_ptr = nullptr;
		m_state.reset();
	}

private:
	template <class U>
	friend class WeakPtr;
	friend class WeakPtrFactory<T>;
	friend class WeakPtrFactory<std::remove_const_t<T>>;

	WeakPtr(T *ptr, std::shared_ptr<const WeakState> state) : m_ptr(ptr), m_state(std::move(state))
	{
	}

	T *CheckedGet() const
	{
		auto *ptr = Get();
		CHECK(ptr);
		return ptr;
	}

	T *m_ptr = nullptr;
	std::shared_ptr<const WeakState> m_state;
};
