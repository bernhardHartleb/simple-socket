#ifndef NET_TCPSocket_h__
#define NET_TCPSocket_h__

#include "InternetSocket.h"
#include <optional>

namespace NET
{
	//! TCP socket class
	class TCPSocket : public InternetSocket
	{
	public:
		/*!
		 * Construct a TCP socket
		 * \exception SocketException thrown if unable to create the socket
		 */
		TCPSocket( AddressFamily family = IPv4);

		//! Take ownership of an existing native TCP socket descriptor
		/*!
		 * This is intended for sockets created outside simple-socket, for example
		 * listening sockets supplied through systemd socket activation.
		 *
		 * The descriptor must refer to an IPv4 or IPv6 SOCK_STREAM socket using
		 * the TCP protocol. On success ownership is transferred to the returned
		 * object and the descriptor will be closed when that object is destroyed.
		 * The address family IPv4 or IPv6 is detected automatically.
		 *
		 * \param sockfd native socket descriptor to adopt
		 * \return TCPSocket owning sockfd
		 * \exception SocketException if sockfd is invalid or not a TCP socket
		 */
		[[nodiscard]] static TCPSocket adoptNativeHandle( int sockfd);

		// Listen for incoming connections
		using SimpleSocket::listen;

		// Complete async connect attempt
		using SimpleSocket::finishConnect;

		//! Enable or disable TCP_NODELAY
		/*!
		* TCP_NODELAY disables Nagle's algorithm packet buffering. It
		* combines small writes into larger packets before transmission.
		* For small packets this can worsen latency and NODELAY is preferred.
		* This option can be used on connected sockets.
		*
		* \param enable true to enable nodelay
		* \exception SocketException if changing the option fails
		*/
		void setNoDelay( bool enable);

		/*!
		* Enable or disable TCP KeepAlive
		*
		* \param enable true to enable keepalive
		* \exception SocketException if changing the option fails
		*/
		void setKeepAlive( bool enable);

		//! wait for another socket to connect
		/*!
		 * accept() is used to create TCP server applications.
		 * On return it will return the TCPSocket object to the incoming connection.
		 * In blocking mode it will wait until the new connection arrives.
		 * In non-blocking mode the optional return value may be nullopt.
		 *
		 * accept() can be only called on a listening socket.
		 *
		 * \return optional TCPSocket object to the new connection
		 * \exception SocketException
		 */
		[[nodiscard]] std::optional<TCPSocket> accept() const;

		//! wait for another socket to connect
		/*!
		 * timedAccept() will block until a new connection arrives, or the given
		 * timeout runs out. It is used to create TCP server applications. On
		 * success it will return the TCPSocket object to the incoming connection.
		 * On timeout it returns nullopt.
		 *
		 * timedAccept() can only be called on a listening socket.
		 *
		 * \param timeout the timeout in ms after which accept will give up
		 * \return optional TCPSocket object to the new connection, nullopt on timeout
		 * \exception SocketException on other errors
		 */
		[[nodiscard]] std::optional<TCPSocket> timedAccept( int timeout) const;

		// Send the complete buffer
		using SimpleSocket::sendAll;

		// Receive the complete requested buffer
		using SimpleSocket::receiveAll;

	protected:
		// allow construction by accept()
		using InternetSocket::InternetSocket;
	};

} // namespace NET

#endif // NET_TCPSocket_h__
