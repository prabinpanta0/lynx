#include "http/http_request.hpp"
#include "http/http_types.hpp"
#include "utils/string_utils.hpp"
#include <cstddef>
#include <optional>
#include <string_view>

namespace lynx::http
{
	bool http::request::has_header(std::string_view name) const noexcept
	{
		for (const auto& header : headers_)
		{
			if (utils::equals_insensitive(name, header.name))
			{
				return true;
			}
		}
		return false;
	}

	std::optional<std::string_view> http::request::get_header(std::string_view name) const noexcept
	{
		for (const auto& header : headers_)
		{
			if (utils::equals_insensitive(name, header.name))
			{
				return header.value;
			}
		}
		return std::nullopt;
	}

} // namespace lynx::http