#pragma once
#include "pch.h"

namespace terminal_server_cl {
	void sockets_init();												/*socket creation*/
	void sockets_cleanup();												/*socket cleanup*/

	void message_broadcast(const std::string& message, socket_t sender_socket);

	void client_request_join_1(const std::string& message_join, socket_t client_socket);
	void client_request_join_2(const std::string& message_answer);
	void client_request_join_3(const std::string& message_pubkey);
	void client_request_join_4(const std::string message_encrypted_keys);

	void client_request_create(const std::string& server_name, socket_t client_socket);

	THREAD_RETURN client_handler(void* client_socket_ptr);

	void server_run();
	void server_start();
}