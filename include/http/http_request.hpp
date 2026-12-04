#pragma once

/************************************************************************
 *  _   _ _____ _____ ____    ____  _____ ___  _   _ _____ ____ _____   *
 * | | | |_   _|_   _|  _ \  |  _ \| ____/ _ \| | | | ____/ ___|_   _|  *
 * | |_| | | |   | | | |_) | | |_) |  _|| | | | | | |  _| \___ \ | |    *
 * |  _  | | |   | | |  __/  |  _ <| |__| |_| | |_| | |___ ___) || |    *
 * |_| |_| |_|   |_| |_|     |_| \_\_____\__\_\\___/|_____|____/ |_|    *
 *                                                                      *
 *			     Representation of an HTTP request.                     *
 ************************************************************************/

#include "http/http_types.hpp"
#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

namespace lynx::http
{
	class parser;
	class request
	{
		friend http::parser;

	private:
		http::request_line request_line_{};

		http::headers_view headers_{};

		http::body_view body_{};

		constexpr request(http::request_line req_line, http::headers_view req_headers, http::body_view req_body)
			: request_line_(req_line), headers_(req_headers), body_(req_body)
		{
		}

	public:
		[[nodiscard]] http::method get_method() const noexcept
		{
			return request_line_.http_method;
		}

		[[nodiscard]] std::string_view get_target() const noexcept
		{
			return request_line_.req_target;
		}

		[[nodiscard]] http::version get_version() const noexcept
		{
			return request_line_.http_version;
		}

		[[nodiscard]] bool has_header(std::string_view name) const noexcept;

		[[nodiscard]] std::optional<std::string_view> get_header(std::string_view name) const noexcept;

		[[nodiscard]] std::span<const http::header_field> get_headers_view() const noexcept
		{
			return headers_;
		}

		[[nodiscard]] bool has_body() const noexcept
		{
			return !body_.empty();
		}

		[[nodiscard]] std::span<const std::byte> get_body() const noexcept
		{
			return body_;
		}

		[[nodiscard]] size_t content_length() const noexcept
		{
			return body_.size();
		}
	};
} // namespace lynx::http