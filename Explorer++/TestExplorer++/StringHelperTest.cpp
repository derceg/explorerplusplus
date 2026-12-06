// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "../Helper/StringHelper.h"
#include <gtest/gtest.h>
#include <tchar.h>

TEST(StringHelperTest, CheckWildcardMatchSimpleMatches)
{
	EXPECT_EQ(CheckWildcardMatch(_T("*.txt"), _T("Test.txt"), TRUE), TRUE);
	EXPECT_EQ(CheckWildcardMatch(_T("?.txt"), _T("1.txt"), TRUE), TRUE);
	EXPECT_EQ(CheckWildcardMatch(_T("?ab*cd.tx?"), _T("1abefghcd.txt"), TRUE), TRUE);
	EXPECT_EQ(CheckWildcardMatch(_T("Test?1*txt"), _T("Test11test.txt"), TRUE), TRUE);
}

TEST(StringHelperTest, CheckWildcardMatchUnicodeMatches)
{
	EXPECT_EQ(CheckWildcardMatch(L"привет", L"Привет", FALSE), TRUE);
	EXPECT_EQ(CheckWildcardMatch(L"тестовую строку", L"ТЕСТОВУЮ СТРОКУ", FALSE), TRUE);
	EXPECT_EQ(CheckWildcardMatch(L"тестовую строку 2", L"ТЕСТОВУЮ СТРОКУ 2", TRUE), FALSE);
	EXPECT_EQ(CheckWildcardMatch(L"Тест?1*txt", L"Тест11Тест.txt", TRUE), TRUE);
}

TEST(StringHelperTest, FormatSizeString)
{
	auto formattedSize = FormatSizeString(1);
	EXPECT_EQ(formattedSize, L"1 bytes");

	formattedSize = FormatSizeString(1024);
	EXPECT_EQ(formattedSize, L"1.00 KB");

	formattedSize = FormatSizeString(1024 * 1024 * 2);
	EXPECT_EQ(formattedSize, L"2.00 MB");

	formattedSize = FormatSizeString(48169402368);
	EXPECT_EQ(formattedSize, L"44.8 GB");

	formattedSize = FormatSizeString(517637815320);
	EXPECT_EQ(formattedSize, L"482 GB");

	formattedSize = FormatSizeString(1000202039296);
	EXPECT_EQ(formattedSize, L"931 GB");
}

TEST(StringHelperTest, ReplaceCharacterNoMatches)
{
	TCHAR text[] = L"This is a test string";
	ReplaceCharacter(text, 'z', 'y');
	EXPECT_STREQ(text, L"This is a test string");
}

TEST(StringHelperTest, ReplaceCharacter)
{
	TCHAR text[] = L"This is a test string";
	ReplaceCharacter(text, 't', 'b');
	EXPECT_STREQ(text, L"This is a besb sbring");
}

TEST(StringHelperTest, ReplaceCharacterWithStringNoMatches)
{
	TCHAR outputText[64];
	ReplaceCharacterWithString(L"Hello world", outputText, std::size(outputText), 'z',
		L"replacement");
	EXPECT_STREQ(outputText, L"Hello world");
}

TEST(StringHelperTest, ReplaceCharacterWithString)
{
	TCHAR outputText[64];
	ReplaceCharacterWithString(L"Hello world", outputText, std::size(outputText), 'o',
		L"replacement");
	EXPECT_STREQ(outputText, L"Hellreplacement wreplacementrld");
}

TEST(StringHelperTest, TrimStringLeft)
{
	std::wstring text(L"  Test text");
	TrimStringLeft(text, L" ");
	EXPECT_EQ(text, L"Test text");
}

TEST(StringHelperTest, TrimStringRight)
{
	std::wstring text(L"Test text  ");
	TrimStringRight(text, L" ");
	EXPECT_EQ(text, L"Test text");
}

TEST(StringHelperTest, TrimString)
{
	std::wstring text(L"  Test text  ");
	TrimString(text, L" ");
	EXPECT_EQ(text, L"Test text");
}

TEST(StringHelperTest, WideToAnsi)
{
	// The resulting string shouldn't have a terminating NULL character embedded.
	EXPECT_EQ(WideToAnsi(L"Test string"), "Test string");
}

TEST(StringHelperTest, AnsiToWide)
{
	EXPECT_EQ(AnsiToWide("Test string"), L"Test string");
}

TEST(StringHelperTest, WideToUtf8)
{
	EXPECT_EQ(WideToUtf8(L"Test string"), "Test string");
	EXPECT_EQ(WideToUtf8(L"\u00E9"), "\xC3\xA9");
}

TEST(StringHelperTest, Utf8ToWide)
{
	EXPECT_EQ(Utf8ToWide("Test string"), L"Test string");
	EXPECT_EQ(Utf8ToWide("\xC3\xA9"), L"\u00E9");
}
