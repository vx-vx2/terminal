#include "terminal.h"

namespace terminal {


	bool server_run()
	{
		const int port = PORT;
		int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
		if (serverSocket == 0) {
			perror("Socket failed");
			return 0;
		}

		struct sockaddr_in address;
		memset(&address, 0, sizeof(address));
		address.sin_family = AF_INET;
		address.sin_addr.s_addr = INADDR_ANY;
		address.sin_port = htons(port);

		if (bind(serverSocket, (struct sockaddr*)&address, sizeof(address)) < 0) {
			perror("bind failed");
			close(serverSocket);
			return 0;
		}

		if (listen(serverSocket, 10) == -1) {
			perror("Listen failed");
			close(serverSocket);
			return 0;
		}

		std::cout << "Running on port: " << port << std::endl;


		std::mutex mutex_servers;
		std::mutex mutex_joiners;
		std::recursive_mutex mutex_clients;

		std::map<socket_t, std::pair<std::string, std::string>> clients;    /*clientsocket:clientname:current_server*/
		std::map<std::string, socket_t> servers;                            /*servername:serverownerClientSocket*/
		std::map<std::string, std::pair<socket_t, std::string>> joiners;    /*clientnames*/

		std::vector<std::thread> clientThreads;

		while (true) {
			sockaddr_in client_addr;
			socklen_t client_len = sizeof(client_addr);
			socket_t clientSocket = accept(serverSocket, (struct sockaddr*)&client_addr, &client_len);

			if (clientSocket < 0) {
				perror("Accept failed");
				continue;
			}

			{
				std::random_device rd;
				std::mt19937 gen(rd());
				std::uniform_int_distribution<int> dist(0, 100000);
				std::string clientName = std::to_string(dist(gen));
				clients[clientSocket] = { clientName, "general" };

			}

			clientThreads.emplace_back(std::thread(client_handle, clientSocket, std::ref(clients), std::ref(servers), std::ref(joiners), std::ref(mutex_servers), std::ref(mutex_joiners), std::ref(mutex_clients)));
		}

		for (auto& t : clientThreads) {
			if (t.joinable()) {
				t.join();
			}
		}

		// Close the server socket
		close(serverSocket);
		return 1;
	}

	void client_handle(
		socket_t client_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::mutex& mutex_servers,
		std::mutex& mutex_joiners,
		std::recursive_mutex& mutex_clients
		)
	{
		const int bufferSize = 5000;
		char buffer[bufferSize];
		bool isLoggedIn = false;
		int right = 0;
		const auto p1 = std::chrono::system_clock::now();
		auto timestamp_old = std::chrono::steady_clock::now();

		std::chrono::seconds duration(600);


		while (true) {
			// Read client request
			/*
			auto timestamp_new = std::chrono::steady_clock::now();

			if (timestamp_new - timestamp_old >= duration) {
				isLoggedIn = false;
				sendMessage(client_socket, "Logged out after 10 minutes.");
				break;
			}*/

			memset(buffer, 0, bufferSize);
			int bytesRead = recv(client_socket, buffer, bufferSize - 1, 0);

			if (bytesRead <= 0) {
				// Connection closed by the client or error
				break;
			}

			// Process the request

			client_handle_request(client_socket, buffer, isLoggedIn, right, clients, servers, joiners, std::ref(mutex_servers), std::ref(mutex_joiners), std::ref(mutex_clients));
			/*
			if (!isLoggedIn) {
				break;
			} */
		}

		// Close the connection
		close(client_socket);
	}

	void client_handle_request(socket_t& client_socket, char* buffer, bool& isLoggedIn, int& right,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::mutex& mutex_servers,
		std::mutex& mutex_joiners,
		std::recursive_mutex& mutex_clients
	)
	{
		/*
		const char* key;
		if (!isLoggedIn) {

			removeSubstring(request, "KEY");

			split_string_native(request, ':', key, hwid);

			if (!logInCheck(request, clientSocket)) {
				sendMessage(clientSocket, "DENIED");
				isLoggedIn = false;
				return;
			}

			right = userRight(key);
			if (right < 0) {
				sendMessage(clientSocket, "DENIED");
				isLoggedIn = false;
				return;
			}

			sendMessage(clientSocket, "ACCEPTED");
			int timeRemaining = timeRemainingOnKey(std::string(key));
			std::string timeMsg = "Time remaining: " + std::to_string(timeRemaining);
			sendMessage(clientSocket, timeMsg);

			isLoggedIn = true;
			return;
		}
		*/

		if (std::strstr(buffer,	flag_join)) {
			remove_substring_native(buffer, flag_join);
			client_request_join_1(buffer, client_socket, std::ref(mutex_joiners), joiners, clients, servers);
		}
		else if (std::strstr(buffer, flag_joinanswer)) {
			remove_substring_native(buffer, flag_joinanswer);
			client_request_join_2(buffer, std::ref(mutex_joiners), joiners);
		}
		else if (std::strstr(buffer, flag_joinpubkey)) {
			remove_substring_native(buffer, flag_joinpubkey);
			client_request_join_3(buffer, std::ref(mutex_joiners), joiners, servers);
		}
		else if (std::strstr(buffer, flag_joinencryptedkeys)) {
			remove_substring_native(buffer, flag_joinencryptedkeys);
			client_request_join_4(buffer, std::ref(mutex_joiners), clients, joiners);
		}
		else if (std::strstr(buffer, flag_create)) {
			remove_substring_native(buffer, flag_create);
			client_request_create(buffer, client_socket, clients, servers);
		}
		else if (std::strstr(buffer, flag_broadcast)) {
			auto it = clients.find(client_socket);
			message_broadcast(std::string(it->second.first + ": " + std::string(buffer)), client_socket, clients);
		}


	}

	void message_broadcast(const std::string& message, socket_t sender_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients)
	{
		std::string senderServer = clients[sender_socket].second;

		for (const auto& client : clients) {
			if (client.first != sender_socket && client.second.second == senderServer) {
				send(client.first, message.c_str(), message.length(), 0);
			}
		}
	}

	void client_request_join_1(const std::string& message_join, socket_t client_socket,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers
		)
	{
		const char* servername;
		const char* serverpassword;

		split_string_native(message_join.c_str(), ':', servername, serverpassword);

		mutex_joiners.lock();

		auto it = servers.find(servername);

		if (it != servers.end()) {
			std::string relay_msg = flag_joinrequest + clients[client_socket].first + flag_constant + message_join;
			send(it->second, relay_msg.c_str(), relay_msg.length(), 0);
			std::cout << relay_msg << std::endl;
		}
		else {
			std::string msg_DENIED = "DENIED";
			send(client_socket, msg_DENIED.c_str(), msg_DENIED.length(), 0);
		}

		joiners[clients[client_socket].first] = { client_socket, servername };
		mutex_joiners.unlock();
	}

	void client_request_join_2(const std::string& message_answer,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners)
	{
		const char* joiner_name;
		const char* after;
		std::string relay_msg;

		split_string_native(message_answer.c_str(), flag_constant, joiner_name, after);

		mutex_joiners.lock();

		auto it = joiners.find(joiner_name);

		if (it != joiners.end()) {
			std::string relay_msg = flag_joinanswer + message_answer;
			send(it->second.first, relay_msg.c_str(), relay_msg.length(), 0);
			if (message_answer.find("DENIED") != std::string::npos) {
				joiners.erase(it);
			}
		}
		else {
			std::cout << "could not find: " << joiner_name << std::endl;
		}
		mutex_joiners.unlock();
	}

	void client_request_join_3(const std::string& message_pubkey,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::map<std::string, socket_t>& servers)
	{
		const char* joiner_name;
		const char* after;

		split_string_native(message_pubkey.c_str(), flag_constant, joiner_name, after);

		mutex_joiners.lock();
		auto it = joiners.find(joiner_name);

		if (it != joiners.end()) {
			auto it_second = servers.find(it->second.second);
			if (it_second != servers.end()) {
				std::string msg_relay = flag_joinpubkey + message_pubkey;
				std::cout << "send joinrequest3" << std::endl;
				send(it_second->second, msg_relay.c_str(), msg_relay.length(), 0);
			}
			else {
				joiners.erase(it);
				std::string msg_DENIED = "DENIED";
				send(it->second.first, msg_DENIED.c_str(), msg_DENIED.length(), 0);
			}
		}
		else {
			std::string msg_DENIED = "DENIED";
			send(it->second.first, msg_DENIED.c_str(), msg_DENIED.length(), 0);
		}
		mutex_joiners.unlock();
	}

	void client_request_join_4(const std::string message_encrypted_keys,
		std::mutex& mutex_joiners,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners
	)
	{
		const char* joiner_name;
		const char* after;

		split_string_native(message_encrypted_keys.c_str(), flag_constant, joiner_name, after);

		mutex_joiners.lock();

		auto it = joiners.find(joiner_name);

		if (it != joiners.end()) {
			auto it_client = clients.find(it->second.first);
			if (it_client != clients.end()) {
				it_client->second.second = it->second.second;
				std::string relay_msg = flag_joinencryptedkeys + message_encrypted_keys;
				std::cout << "send joinrequest4" << std::endl;
				send(it->second.first, relay_msg.c_str(), relay_msg.length(), 0);
			}
			joiners.erase(it);
		}
		mutex_joiners.unlock();
	}

	void client_request_create(const std::string& server_name, socket_t client_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers)
	{
		//mutex_servers.lock();

		servers[server_name] = client_socket;
		clients[client_socket].second = server_name;
		//mutex_servers.unlock();
		send(client_socket, "SERVER CREATED SUCCESSFULLY", 27, 0);
	}
}