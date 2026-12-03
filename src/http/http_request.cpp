#include "http/http_request.hpp"
#include "http/http_types.hpp"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string_view>

namespace lynx::http
{
	bool http::request::has_header(std::string_view target) const
	{
		const auto it{std::ranges::find(headers_, target, &header_field::name)};
		return (it == headers_.end()) ? false : true;
	}

	std::optional<std::string_view> http::request::get_header(std::string_view target) const
	{
		auto idx{std::ranges::find(headers_, target, &header_field::name)};
		if (idx == headers_.end())
		{
			return std::nullopt;
		}
		return idx->value;
	}

} // namespace lynx::http