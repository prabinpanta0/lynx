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

		request() = default;

	public:
		[[nodiscard]] http::method get_method() const
		{
			return request_line_.http_method;
		}

		[[nodiscard]] const std::string_view get_uri() const
		{
			return request_line_.req_target;
		}

		[[nodiscard]] http::version get_version() const
		{
			return request_line_.http_version;
		}

		[[nodiscard]] bool has_header(std::string_view target) const;

		[[nodiscard]] std::optional<std::string_view> get_header(std::string_view name) const;

		[[nodiscard]] bool has_body() const
		{
			return !body_.empty();
		}

		[[nodiscard]] const std::span<const std::byte> get_body() const
		{
			return body_;
		}

		[[nodiscard]] size_t content_length() const
		{
			return body_.size();
		}
	};
} // namespace lynx::http