// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "../Helper/UserDataStore.h"
#include <gtest/gtest.h>

using namespace testing;

namespace
{

struct TestDataType
{
	int val1 = 0;
	int val2 = 0;

	bool operator==(const TestDataType &) const = default;
};

}

TEST(UserDataStoreTest, MaybeGet)
{
	UserDataStore store;

	EXPECT_EQ(store.MaybeGet<TestDataType>(), nullptr);

	TestDataType data = { 4, 7 };
	store.Set(data);
	EXPECT_THAT(store.MaybeGet<TestDataType>(), Pointee(data));
}

TEST(UserDataStoreTest, Remove)
{
	UserDataStore store;

	TestDataType data;
	store.Set(data);

	store.Remove<TestDataType>();
	EXPECT_EQ(store.MaybeGet<TestDataType>(), nullptr);
}
