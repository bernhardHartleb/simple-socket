#include "UnixSocket.h"
#include "SockAddress.h"

#include <sys/socket.h>
#include <unistd.h>

using namespace NET;

UnixSocket::UnixSocket( int type, int protocol)
: SimpleSocket( AF_UNIX, type, protocol)
{}

UnixSocket::UnixSocket( AdoptSocketTag tag, int sockfd, int type)
: SimpleSocket( tag, sockfd, type)
{}

UnixSocket::UnixSocket( UnixSocket&& other) noexcept
: SimpleSocket(std::move(other))
, m_boundPath(std::move(other.m_boundPath))
{
	other.m_boundPath.clear();
}

UnixSocket& UnixSocket::operator=( UnixSocket&& other) noexcept
{
	if( this != &other)
	{
		if( !m_boundPath.empty())
			::unlink(m_boundPath.c_str());

		SimpleSocket::operator=(std::move(other));
		m_boundPath = std::move(other.m_boundPath);
		other.m_boundPath.clear();
	}
	return *this;
}

UnixSocket::~UnixSocket()
{
	if( !m_boundPath.empty())
		::unlink( m_boundPath.c_str());
}

ConnectResult UnixSocket::connect( std::string_view peerPath)
{
	SockAddress addr( peerPath);
	return SimpleSocket::connect( addr);
}

void UnixSocket::bind( std::string_view localPath)
{
	SockAddress addr( localPath);

	if( ::bind( m_socket, addr.data(), addr.length()) < 0)
		throw SocketException("Set of local path failed (bind)");

	m_boundPath = localPath;
}

std::string UnixSocket::localPath() const
{
	SockAddress addr;

	if( ::getsockname( m_socket, addr.data(), addr.lengthPtr()) < 0)
		throw SocketException("Fetch of local path failed (getsockname)");

	return addr.address();
}

std::string UnixSocket::peerPath() const
{
	SockAddress addr;

	if( ::getpeername( m_socket, addr.data(), addr.lengthPtr()) < 0)
	{
		if( errno == ENOTCONN) return {};
		throw SocketException("Fetch of peer path failed (getpeername)");
	}
	return addr.address();
}

UnixSocket::PeerCredentials UnixSocket::peerCredentials() const
{
#if defined(__linux__)
	struct ucred creds{};
	socklen_t len = sizeof(creds);

	if( ::getsockopt( m_socket, SOL_SOCKET, SO_PEERCRED, &creds, &len) < 0)
		throw SocketException("Fetch of SO_PEERCRED failed (getsockopt)");

	if( creds.uid == static_cast<uid_t>(-1) ||
	    creds.gid == static_cast<gid_t>(-1))
		throw SocketException("Peer credentials unavailable", false);

	return { creds.pid, creds.uid, creds.gid };
#else
#error "Peer credentials not implemented for this platform"
#endif
}
