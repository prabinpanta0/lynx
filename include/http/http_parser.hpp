#pragma once

#include "http/http_types.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace lynx::http
{
	class request;
	class parser
	{
	public:
		enum class status : std::uint8_t
		{
			incomplete_data,
			complete,
			error
		};

		enum class state : std::uint8_t
		{
			request_line,
			headers,
			body,
			done,
			error
		};

	private:
		http::request_line request_line_{};
		http::headers_view headers_{};
		http::body_view body_{};

		state state_{state::request_line};

		std::size_t parsed_offset_{0};

		std::size_t content_length_{0};

		[[nodiscard]] bool parse_request_line(std::span<const std::byte> buffer) noexcept;

		[[nodiscard]] std::optional<http::headers_view> parse_header(std::span<const std::byte> data);

		[[nodiscard]] std::optional<http::body_view> parse_body(std::span<const std::byte> data);

	public:
		parser::status parse(std::span<const std::byte> data);

		bool is_complete() const;

		[[nodiscard]] std::optional<http::request> get_request() const;

		void reset();
	};
} // namespace lynx::http