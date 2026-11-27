#include <simple_socket/EventLoop.h>
#include <simple_socket/TCPSocket.h>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <iostream>

// Event-driven TCP echo server for multiple clients using simple-socket in a single thread.

class EchoServer
{
	// Maximum number of unset application buffer per client
	static constexpr std::size_t MaxPending = 256 * 1024;

	struct Client
	{
		explicit Client(NET::TCPSocket&& s) : socket(std::move(s)) {}
		NET::TCPSocket socket;
		std::string output;
		std::size_t sent = 0;
		bool inputClosed = false;
		std::size_t queued() const noexcept { return output.size() - sent; }
	};

public:
	explicit EchoServer(unsigned short port)
	{
		m_listener.setReuseAddress(true);
		m_listener.bind("127.0.0.1", port);
		m_listener.listen();
		m_listener.setBlocking(false); // Inherited by clients

		m_events.add(m_listener.nativeHandle(), NET::EventLoop::Read,
			[this](int, NET::EventLoop::Events flags) { onAccept(flags); });

		std::cout << "Listening on 127.0.0.1:" << m_listener.getLocalPort() << "\n";
	}

	void run() { m_events.run(); }
	void stop() { m_events.stop(); }

private:
	void onAccept(NET::EventLoop::Events flags)
	{
		if (flags & (NET::EventLoop::Error | NET::EventLoop::Hangup))
			throw std::runtime_error("Listening socket failure");

		// Accept all queued connections without blocking.
		while (auto incoming = m_listener.accept())
		{
			const int fd = incoming->nativeHandle();

			// Attempt to add first before adding client to our list.
			m_events.add(fd, NET::EventLoop::Read | NET::EventLoop::PeerClosed,
				[this](int clientFd, NET::EventLoop::Events flags) { onClient(clientFd, flags); });

			m_clients.emplace(fd, std::move(*incoming));
			std::cout << "Connected fd=" << fd << "\n";
		}
	}

	void closeClient(int fd)
	{
		m_events.remove(fd); // Unregister before destroying the descriptor.
		m_clients.erase(fd);
		std::cout << "Closed fd=" << fd << "\n";
	}

	void readClient(Client& client)
	{
		char buffer[8192];
		while (!client.inputClosed && client.queued() < MaxPending)
		{
			const auto capacity = std::min(sizeof(buffer), MaxPending - client.queued());
			const NET::IOResult result = client.socket.receive(buffer, capacity);

			switch (result.status)
			{
			case NET::IOStatus::Success:
				if (result.bytes == 0) throw std::logic_error("TCP receive made no progress");
				// Compact already-sent bytes before appending more data.
				if (client.sent != 0) {
					client.output.erase(0, client.sent);
					client.sent = 0;
				}
				client.output.append(buffer, result.bytes);
				break;
			case NET::IOStatus::WouldBlock:
				return;
			case NET::IOStatus::PeerDisconnected:
				client.inputClosed = true;
				return;
			default:
				throw std::runtime_error("Unexpected TCP receive status");
			}
		}
	}

	bool writeClient(Client& client)
	{
		while (client.queued() != 0)
		{
			const auto position = client.output.data() + client.sent;
			const NET::IOResult result = client.socket.send(position, client.queued());

			switch (result.status)
			{
			case NET::IOStatus::Success:
				if (result.bytes == 0) throw std::logic_error("TCP send made no progress");
				client.sent += result.bytes;
				break;
			case NET::IOStatus::WouldBlock:
				return true;
			case NET::IOStatus::PeerDisconnected:
				return false;
			default:
				throw std::runtime_error("Unexpected TCP send status");
			}
		}

		client.output.clear();
		client.sent = 0;
		return true;
	}

	void onClient(int fd, NET::EventLoop::Events flags)
	{
		const auto it = m_clients.find(fd);
		if (it == m_clients.end()) return;
		Client& client = it->second;

		try {
			// Read before reacting to peer shutdown; FIN may accompany data.
			if (!client.inputClosed &&
				(flags & (NET::EventLoop::Read | NET::EventLoop::PeerClosed |
				          NET::EventLoop::Hangup | NET::EventLoop::Error)))
				readClient(client);

			if (client.queued() != 0 && !writeClient(client)) {
				closeClient(fd);
				return;
			}

			if (flags & (NET::EventLoop::Error | NET::EventLoop::Hangup)) {
				closeClient(fd);
				return;
			}

			if (client.inputClosed && client.queued() == 0) {
				closeClient(fd);
				return;
			}

			NET::EventLoop::Events interests = 0;

			// Pause reads on slow clients; resume when output buffer capacity becomes available
			if (!client.inputClosed && client.queued() < MaxPending)
				interests |= NET::EventLoop::Read | NET::EventLoop::PeerClosed;

			// Pause writes when no more data is queued
			if (client.queued() != 0)
				interests |= NET::EventLoop::Write;

			m_events.modify(fd, interests);

		} catch (const std::exception& e) {
			std::cerr << "Client " << fd << ": " << e.what() << "\n";
			closeClient(fd);
		}
	}

	NET::TCPSocket m_listener;
	std::unordered_map<int, Client> m_clients;
	NET::EventLoop m_events;
};

int main(int argc, char** argv)
{
	try
	{
		const int port = (argc == 2) ? std::stoi(argv[1]) : 47777;
		if (argc > 2 || port <= 0 || port > 65535)
			throw std::invalid_argument("Usage: TCP_Event_Server [1..65535]");

		EchoServer server(static_cast<unsigned short>(port));
		server.run();
		return 0;
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}
}
