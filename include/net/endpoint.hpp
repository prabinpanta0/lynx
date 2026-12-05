#pragma once

/***********************************************************
 *       _____ _   _ ____  ____   ___ ___ _   _ _____      *
 *      | ____| \ | |  _ \|  _ \ / _ \_ _| \ | |_   _|     *
 *      |  _| |  \| | | | | |_) | | | | ||  \| | | |       *
 *      | |___| |\  | |_| |  __/| |_| | || |\  | | |       *
 *      |_____|_| \_|____/|_|    \___/___|_| \_| |_|       *
 *                                                         *
 * endpoint stores an IP address and port for socket use.  *
 * It validates and converts addresses between native and  *
 * presentation forms for IPv4 and IPv6.                   *
 ***********************************************************/

#include "endpoint_error.hpp"
#include <arpa/inet.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <netinet/in.h>
#include <span>
#include <string_view>
#include <sys/socket.h>
#include <type_traits>

namespace lynx::net
{

	/*
	 * Stores the maximum number of decimal digits needed to represent a
	 * uint16_t port. It reserves capacity for formatting the port portion
	 * of an IPv4 or IPv6 endpoint string.
	 */
	constexpr std::size_t MAX_PORT_DIGITS{std::numeric_limits<std::uint16_t>::digits10 + 1};

	/*
	 * Represents a network endpoint independently of native socket structures.
	 * It stores the address family, a fixed-size binary IP address, and the
	 * transport port. The representation supports conversion to and from
	 * sockaddr structures and text formatting for IPv4 and IPv6.
	 *
	 * The fixed-size address buffer allows endpoints to remain small and
	 * trivially copyable. IPv4 addresses occupy the first four bytes, while
	 * IPv6 addresses occupy all 16 bytes.
	 */
	class endpoint
	{
	public:
		/*
		 * Identifies the address family represented by an endpoint.
		 * none denotes an uninitialized or incomplete endpoint, while ipv4
		 * and ipv6 select their corresponding native socket address layouts.
		 */
		enum class ip_family : std::uint8_t
		{
			none,
			ipv4,
			ipv6
		};

		/*
		 * Creates an endpoint from presentation-form IP text and a port.
		 * ip must be non-empty, contain no embedded null character, fit the
		 * INET6 presentation buffer, and be valid for the requested family.
		 *
		 * On success, the result stores the family and binary address as a
		 * 16-byte network-order buffer together with the host-order port.
		 * On failure, invalid_ip identifies invalid text or family mismatch,
		 * while unsupported_family identifies a family other than ipv4 or ipv6.
		 */
		[[nodiscard]] static std::expected<endpoint, endpoint_error> create(const ip_family family,
																			std::string_view ip,
																			const std::uint16_t port) noexcept;

		/*
		 * Creates an endpoint from a native sockaddr_storage structure.
		 * storage.ss_family determines whether sockaddr_in or sockaddr_in6 is
		 * expected. len must cover that complete structure and not exceed
		 * sizeof(sockaddr_storage).
		 *
		 * On success, the native address and network-order port are copied into
		 * the portable 16-byte address buffer and host-order port. On failure,
		 * invalid_address_len identifies a missing or oversized length, and
		 * unsupported_family identifies a native family outside IPv4 and IPv6.
		 */
		[[nodiscard]] static std::expected<endpoint, endpoint_error> create(const sockaddr_storage& storage,
																			socklen_t len) noexcept;

		/*
		 * Converts the endpoint into its corresponding native sockaddr layout.
		 * out is populated as sockaddr_in for IPv4 or sockaddr_in6 for IPv6,
		 * and the returned length is suitable for socket API address arguments.
		 *
		 * On success, the return value is sizeof(sockaddr_in) or
		 * sizeof(sockaddr_in6). An unsupported family leaves out zero-initialized
		 * and returns zero; no partial native structure is produced.
		 */
		[[nodiscard]] socklen_t to_native(sockaddr_storage& out) const noexcept;

		/*
		 * Formats the binary IP address into the caller-provided character
		 * buffer using presentation form. IPv4 is written as "address:port",
		 * while IPv6 is written as "[address]:port" to keep the port
		 * unambiguous from the colon-separated address.
		 *
		 * The returned string_view references out and remains valid only until
		 * out is modified or destroyed. An empty or insufficient buffer,
		 * unsupported family, or native or decimal conversion failure produces
		 * an endpoint_error without returning a partial address.
		 */
		[[nodiscard]] std::expected<std::string_view, endpoint_error> format_to_str(std::span<char> out) const noexcept;

		/*
		 * Returns the address family represented by this endpoint.
		 */
		[[nodiscard]] constexpr ip_family get_family() const noexcept
		{
			return family;
		}

		/*
		 * Returns the transport port in host byte order.
		 */
		[[nodiscard]] constexpr std::uint16_t get_port() const noexcept
		{
			return port;
		}

		/*
		 * Compares endpoints by address family, binary IP address, and
		 * transport port.
		 */
		friend constexpr bool operator==(const endpoint& lhs, const endpoint& rhs) noexcept
		{
			return (&lhs == &rhs) || ((lhs.family == rhs.family) && (lhs.ip == rhs.ip) && (lhs.port == rhs.port));
		}

	private:
		/*
		 * Constructs an endpoint from validated address-family, binary-address,
		 * and host-order port values. This private constructor is used only by
		 * the endpoint creation overloads.
		 */
		constexpr endpoint(const ip_family addr_family,
						   const std::array<std::byte, 16>& ip_addr,
						   const std::uint16_t port_num) noexcept
			: family(addr_family), ip(ip_addr), port(port_num)
		{
		}

		/*
		 * Stores the endpoint's portable address family.
		 */
		ip_family family{ip_family::none};

		/*
		 * Stores the binary IP address in network representation.
		 * IPv4 data occupies bytes zero through three; IPv6 data occupies
		 * all 16 bytes.
		 */
		std::array<std::byte, 16> ip{};

		/*
		 * Stores the transport port in host byte order.
		 */
		std::uint16_t port{};
	};

	/*
	 * Verifies that endpoint is a trivially copyable value type with fixed
	 * storage and no hidden resources or lifetime requirements.
	 */
	static_assert(std::is_trivially_copyable_v<endpoint>);

} // namespace lynx::net