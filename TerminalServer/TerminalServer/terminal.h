#pragma once

#include "terminal_flags.h"
#include <iostream>
#include <string>
#include <cstring>      // for strlen
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>     // for close()
#include <sstream>
#include <vector>
#include <memory>
#include <thread>
#include <filesystem>
#include <fstream>
#include <dlfcn.h>
#include <mutex>
#include <map>
#include <unordered_map>
#include <random>

#include "util.h"

typedef int socket_t;
#define KEY 333
#define PORT 8080

using namespace util;
using namespace terminal_flags;

namespace terminal {

	void message_broadcast(const std::string& message, socket_t sender_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients);

	void client_request_join_1(const std::string& message_join, socket_t client_socket,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers
	);

	void client_request_join_2(const std::string& message_answer,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners);

	void client_request_join_3(const std::string& message_pubkey,
		std::mutex& mutex_joiners,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::map<std::string, socket_t>& servers);

	void client_request_join_4(const std::string message_encrypted_keys,
		std::mutex& mutex_joiners,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners
	);

	void client_request_create(const std::string& server_name, socket_t client_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers);

	void client_handle_request(socket_t& clientSocket, char* request, bool& isLoggedIn, int& right,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::mutex& mutex_servers,
		std::mutex& mutex_joiners,
		std::recursive_mutex& mutex_clients
	);

	void client_handle(
		socket_t client_socket,
		std::map<socket_t, std::pair<std::string, std::string>>& clients,
		std::map<std::string, socket_t>& servers,
		std::map<std::string, std::pair<socket_t, std::string>>& joiners,
		std::mutex& mutex_servers,
		std::mutex& mutex_joiners,
		std::recursive_mutex& mutex_clients
	);

	bool server_run();
}