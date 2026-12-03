#pragma once

/*************************************************************
 *  _   _ _____ _____ ____    _______   ______  _____ ____   *
 * | | | |_   _|_   _|  _ \  |_   _\ \ / /  _ \| ____/ ___|  *
 * | |_| | | |   | | | |_) |   | |  \ V /| |_) |  _| \___ \  *
 * |  _  | | |   | | |  __/    | |   | | |  __/| |___ ___) | *
 * |_| |_| |_|   |_| |_|       |_|   |_| |_|   |_____|____/  *
 *                                                           *
 *     Shared types for HTTP request and response data.      *
 *************************************************************/

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace lynx::http
{

	inline constexpr std::string_view crlf{"\r\n"};

	enum class method : std::uint8_t
	{
		INVALID,
		GET,
		HEAD,
		POST,
		PUT,
		DELETE,
		OPTIONS,
	};

	[[nodiscard]] constexpr bool is_valid_method(http::method http_method) noexcept
	{
		switch (http_method)
		{
		case method::GET:
		case method::HEAD:
		case method::POST:
		case method::PUT:
		case method::DELETE:
		case method::OPTIONS:
			return true;

		case method::INVALID:
			return false;
		}
		return false;
	}

	[[nodiscard]] constexpr std::string_view method_str(http::method http_method) noexcept
	{
		switch (http_method)
		{
		case method::GET:
			return "GET";
		case method::HEAD:
			return "HEAD";
		case method::POST:
			return "POST";
		case method::PUT:
			return "PUT";
		case method::DELETE:
			return "DELETE";
		case method::OPTIONS:
			return "OPTIONS";
		case method::INVALID:
		default:
			return "INVALID";
		}
	}

	enum class version : std::uint8_t
	{
		invalid,
		http_1_0,
		http_1_1,
	};

	inline constexpr std::array<std::string_view, 3> version_strings{
		"INVALID",
		"HTTP/1.0",
		"HTTP/1.1",
	};

	[[nodiscard]] constexpr std::string_view version_str(version vers) noexcept
	{
		return version_strings[static_cast<std::size_t>(vers)];
	}

	struct request_line
	{
		std::string_view req_target{};
		http::method http_method{};
		http::version http_version{};
	};

	struct status_line
	{
		std::string_view resp_reason_phrase{};
		std::uint16_t resp_status_code{};
		http::version http_version{};
	};

	struct header_field
	{
		std::string_view name{};
		std::string_view value{};
	};

	using headers_view = std::span<const http::header_field>;

	using body_view = std::span<const std::byte>;

} // namespace lynx::http