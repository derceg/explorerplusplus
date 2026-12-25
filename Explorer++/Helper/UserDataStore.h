// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <any>
#include <typeindex>
#include <unordered_map>

class UserDataStore
{
public:
	template <typename T>
	void Set(T value)
	{
		m_entries.insert_or_assign(std::type_index(typeid(T)), std::move(value));
	}

	template <typename T>
	const T *MaybeGet() const
	{
		auto itr = m_entries.find(std::type_index(typeid(T)));

		if (itr == m_entries.end())
		{
			return nullptr;
		}

		auto *value = std::any_cast<T>(&itr->second);
		CHECK(value);

		return value;
	}

	template <typename T>
	void Remove()
	{
		m_entries.erase(std::type_index(typeid(T)));
	}

private:
	std::unordered_map<std::type_index, std::any> m_entries;
};
