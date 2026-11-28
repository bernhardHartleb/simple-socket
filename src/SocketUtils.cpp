#include "SocketUtils.h"
#include "SimpleSocket.h"

#include <arpa/inet.h>
#include <netdb.h>

#include <algorithm>
#include <cstring>
#include <memory>

using namespace NET;

std::string NET::resolveHostname( const std::string& hostname, AddressFamily family)
{
	return resolveHostnameAll( hostname, family).front();
}

std::vector<std::string> NET::resolveHostnameAll( const std::string& hostname, AddressFamily family)
{
	addrinfo hints = {};
	hints.ai_family = (family == IPv6 ? AF_INET6 : AF_INET);

	addrinfo* result = nullptr;
	int status = getaddrinfo( hostname.c_str(), nullptr, &hints, &result);
	if( status != 0)
		throw SocketException( gai_strerror(status), false);

	std::unique_ptr<addrinfo, decltype(&::freeaddrinfo)>
		result_guard( result, &::freeaddrinfo);

	std::vector<std::string> addresses;
	for( auto* entry = result; entry != nullptr; entry = entry->ai_next)
	{
		char address[NI_MAXHOST];
		status = getnameinfo( entry->ai_addr, entry->ai_addrlen, address, sizeof(address), nullptr, 0, NI_NUMERICHOST);
		if( status != 0)
			throw SocketException( gai_strerror(status), false);

		// deduplicate results while preserving resovler order
		if( std::find( addresses.begin(), addresses.end(), address) == addresses.end())
			addresses.emplace_back( address);
	}

	if( addresses.empty())
		throw SocketException("No addresses resolved", false);

	return addresses;
}

unsigned short NET::resolveService( const std::string& service, const std::string& protocol)
{
	struct servent* serv;
	if( protocol.empty())
		serv = getservbyname( service.c_str(), nullptr);
	else
		serv = getservbyname( service.c_str(), protocol.c_str());

	if(serv)
		return ntohs( serv->s_port);
	return 0;
}
