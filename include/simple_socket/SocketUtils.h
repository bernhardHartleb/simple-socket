#ifndef NET_SocketUtils_h__
#define NET_SocketUtils_h__

#include "SimpleSocket.h"

#include <string>
#include <vector>

namespace NET
{
	//! Resolve a hostname to the first available IP address.
	/*!
	* \param hostname hostname to resolve
	* \param family requested address family
	* \return resolved IP address
	* \exception SocketException if resolution failed
	*/
	std::string resolveHostname( const std::string& hostname, AddressFamily family = IPv4);

	//! Resolve a hostname to all available IP addresses.
	/*!
	* Returns unique addresses in the order provided by the system resolver.
	*
	* \param hostname hostname to resolve
	* \param family requested address family
	* \return resolved IP addresses
	* \exception SocketException if resolution failed
	*/
	std::vector<std::string> resolveHostnameAll( const std::string& hostname, AddressFamily family = IPv4);

	/*!
	 * Resolve the specified service for the specified protocol to the
	 * corresponding port number in host byte order.
	 *
	 * \param service service to resolve (e.g. "http")
	 * \param protocol protocol of service to resolve. Default is "tcp".
	 * To match to any protocol, pass an empty string ("").
	 * \return port number fetched from the database. 0 if no match found.
	 */
	unsigned short resolveService( const std::string& service, const std::string& protocol = "tcp");
}
#endif // NET_SocketUtils_h__
