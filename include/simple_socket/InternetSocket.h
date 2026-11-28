#ifndef NET_InternetSocket_h__
#define NET_InternetSocket_h__

#include "SimpleSocket.h"

namespace NET
{
	//! Internet socket class
	/*!
	 * InternetSocket is the base class for all sockets that use address/port to
	 * identify communication endpoints. Those are all classes that are used for
	 * protocols that build on the IP protocol. (TCP/UDP/etc.).
	 * It provides the basic interface for connecting and binding the socket to
	 * an address/interface.
	 */
	class InternetSocket : public SimpleSocket
	{
	public:
		//! Enable or disable local address reuse
		/*!
		* SO_REUSEADDR allows binding a local address that may still be
		* associated with previous connections, e.g. TCP connections in
		* TIME_WAIT. This option should be set before bind().
		*
		* \param enable true to enable address reuse
		* \exception SocketException if changing the option fails
		*/
		void setReuseAddress( bool enable);

		//! establish a connection with the given peer address and port
		/*!
		 * If you are using a connection oriented socket (like TCPSocket),
		 * you have to call connect() on that socket in order to send data.
		 * However, if you are using a non-connection oriented socket
		 * (like UDPSocket), calling connect on that socket will allow you to
		 * use the send() function like on a connection oriented socket.
		 * If not connected, you would have to use sendTo.
		 *
		 * \param peerAddress peer address
		 * \param peerPort peer
		 * \return ConnectResult
		 * \exception SocketException thrown if unable to establish connection
		 */
		ConnectResult connect( std::string_view peerAddress, unsigned short peerPort);

		//! establish a connection with the given peer address and port
		/*!
		 * Provides timeout for TCP socket connection establishment.
		 * When a timeout occurs, the OS may still continue the connection attempt
		 * in the background. Use disconnect() or destroy the socket to stop the attempt.
		 *
		 * If the waiting timeout expires while the connection attempt
		 * is still pending, InProgress is returned.
		 * Use finishConnect() to continue waiting for completion.
		 *
		 * \param peerAddress peer address
		 * \param peerPort peer port
		 * \param timeout the timeout in ms after which connect will give up and return
		 * \exception SocketException thrown if unable to establish connection
		 */
		ConnectResult timedConnect( std::string_view peerAddress, unsigned short peerPort, int timeout);

		/*!
		 * \overload
		 * Instead of the richer function with more arguments, this bind()
		 * binds to any available interface / address
		 */
		void bind( unsigned short localPort = 0);

		//! bind socket to address / port
		/*!
		 * Set the local port to the specified port and the local address
		 * to an interface.
		 *
		 * bind() attaches the local endpoint of the socket to the specified
		 * interface and port.
		 * Typically all servers use bind() to attach to the local port specified by the
		 * used protocol. You just need to call bind if you want to restrict the connection
		 * to a specific local interface, or if you want to listen on a specific port.
		 * If you are just a client using connect() to connect to a server, calling
		 * bind is most likely unnecessary.
		 *
		 * To bind to a port < 1023 you need eighter superuser access, or the SUID bit set on
		 * your program.
		 *
		 * \param localAddress local address
		 * \param localPort local port
		 * \exception SocketException thrown if setting local port fails
		 */
		void bind( std::string_view localAddress, unsigned short localPort = 0);

		/*!
		 * Get the local address (after binding the socket).
		 * \return local address of socket
		 * \exception SocketException thrown if fetch fails
		 */
		std::string localAddress() const;

		/*!
		 * Get the local port (after binding the socket).
		 * \return local port of socket
		 * \exception SocketException thrown if fetch fails
		 */
		unsigned short localPort() const;

		/*!
		 * Get the peer address. Call connect() before using this function.
		 * \return peer address or empty string when not connected
		 * \exception SocketException thrown if unable to fetch peer address
		 */
		std::string peerAddress() const;

		/*!
		 * Get the peer port. Call connect() before using this function.
		 * \return peer port or 0 when not connected
		 * \exception SocketException thrown if unable to fetch peer port
		 */
		unsigned short peerPort() const;

		//! return wether this socket was created for IPv4 or IPv6
		AddressFamily addressFamily() const noexcept { return m_family; }

	protected:
		//! allows a subclass to create new socket
		InternetSocket( AddressFamily family, int type, int protocol);

		//! allows a subclass to take ownership of an existing socket
		InternetSocket( AdoptSocketTag, int sockfd, int type);

		InternetSocket( InternetSocket&& other) noexcept = default;
		InternetSocket& operator=( InternetSocket&& other) noexcept = default;

		// IPv4 or IPv6
		AddressFamily m_family;
	};

} // namespace NET

#endif // NET_InternetSocket_h__
