// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include <windows.h>
#include <functional>
#include <string>
#include <string_view>

enum class SizeDisplayFormat
{
	None = 0,
	Bytes = 1,
	KB = 2,
	MB = 3,
	GB = 4,
	TB = 5,
	PB = 6
};

using StringComparatorFunc =
	std::function<bool(const std::wstring &input, const std::wstring &test)>;

[[nodiscard]] std::wstring FormatSizeString(uint64_t size,
	SizeDisplayFormat sizeDisplayFormat = SizeDisplayFormat::None);
BOOL CheckWildcardMatch(const TCHAR *szWildcard, const TCHAR *szString, BOOL bCaseSensitive);
void ReplaceCharacter(TCHAR *str, TCHAR ch, TCHAR chReplacement);
void ReplaceCharacterWithString(const TCHAR *szBaseString, TCHAR *szOutput, UINT cchMax,
	TCHAR chToReplace, const TCHAR *szReplacement);
void TrimStringLeft(std::wstring &str, const std::wstring &strWhitespace);
void TrimStringRight(std::wstring &str, const std::wstring &strWhitespace);
void TrimString(std::wstring &str, const std::wstring &strWhitespace);
std::string WideToAnsi(std::wstring_view source);
std::wstring AnsiToWide(std::string_view source);
std::string WideToUtf8(std::wstring_view source);
std::wstring Utf8ToWide(std::string_view source);
std::string WideToMultiByte(std::wstring_view source, uint32_t codePage);
std::wstring MultiByteToWide(std::string_view source, uint32_t codePage);
