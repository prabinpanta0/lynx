#pragma once

/****************************************************************************
 * 	    ____ _____ ____  ___ _   _  ____  	 _   _ _____ ___ _     ____     *
 * 	   / ___|_   _|  _ \|_ _| \ | |/ ___| 	| | | |_   _|_ _| |   / ___|    *
 * 	   \___ \ | | | |_) || ||  \| | |  _  	| | | | | |  | || |   \___ \    *
 * 	    ___) || | |  _ < | || |\  | |_| | 	| |_| | | |  | || |___ ___) |   *
 * 	   |____/ |_| |_| \_\___|_| \_|\____| 	 \___/  |_| |___|_____|____/    *
 *                                                                          *
 * String trimming, splitting, conversion, comparison, and URL utilities    *
 ****************************************************************************/

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace lynx::utils
{
	/*
	 * Removes leading and trailing ASCII whitespace from a string view.
	 *
	 * The returned view refers to the original input storage and is empty for
	 * an input containing only whitespace. Whitespace includes space, tab,
	 * carriage return, form feed, newline, and vertical tab.
	 */
	std::string_view trim(std::string_view str);

	/*
	 * Converts all characters in str to lowercase and returns a new string.
	 *
	 * The original input is not modified. Characters are converted using the
	 * C locale's unsigned-character representation of std::tolower.
	 */
	std::string to_lower(std::string_view str);

	std::optional<std::size_t> find_crlf(std::string_view str);

	/*
	 * Splits str into non-empty segments separated by delimeter.
	 *
	 * Empty input and an empty delimiter each return a result containing no
	 * segments. Repeated or trailing separators do not create empty segments.
	 * Matching delimiters are excluded from the returned strings.
	 */
	std::vector<std::string> split(std::string_view str, std::string_view delimeter);

	/*
	 * Separates str at the first occurrence of delimeter.
	 *
	 * On success, returns views for the text before and after the delimiter.
	 * Both views retain references to str's original storage. The delimiter
	 * itself is excluded. Empty input or an empty delimiter has no match.
	 */
	std::optional<std::pair<std::string_view, std::string_view>> split_once(std::string_view str,
																			std::string_view delimeter);

	[[nodiscard]] constexpr char to_ascii_lower(char ch) noexcept
	{
		constexpr unsigned char case_offset{static_cast<unsigned char>('a' - 'A')};
		const unsigned char u_ch{static_cast<unsigned char>(ch)};
		const unsigned char result{static_cast<unsigned char>((u_ch >= 'A' && u_ch <= 'Z') * case_offset + u_ch)};
		return static_cast<char>(result);
	}
	/*
	 * Compares two string views without regard to ASCII letter case.
	 *
	 * The comparison reports success only when the lengths and corresponding
	 * characters are equal after case-insensitive conversion.
	 */
	[[nodiscard]] constexpr bool equals_insensitive(std::string_view a, std::string_view b) noexcept
	{
		if (a.size() != b.size())
		{
			return false;
		}
		for (auto i{0uz}; i < a.size(); ++i)
		{
			auto char_a{to_ascii_lower(a[i])};
			auto char_b{to_ascii_lower(b[i])};
			if (char_a != char_b)
			{
				return false;
			}
		}
		return true;
	}

	/*
	 * Converts str from text into a decimal int.
	 *
	 * Returns std::nullopt when std::from_chars cannot parse the complete
	 * input or when the value falls outside the int range.
	 */
	std::optional<int> to_int(std::string_view str);

	/*
	 * Decodes a URL-style percent-encoded string.
	 *
	 * Valid percent sequences are converted to bytes, plus signs become spaces,
	 * and malformed or incomplete sequences are retained as literal text.
	 */
	std::string url_decode(std::string_view encoded);

	/*
	 * Percent-encodes a string for use in a URL component.
	 *
	 * Unreserved ASCII characters remain unchanged: letters, digits, '-', '_',
	 * '.', and '~'. Every other byte is emitted as two uppercase hexadecimal
	 * digits prefixed by '%'.
	 */
	std::string url_encode(std::string_view decoded);

} // namespace lynx::utils