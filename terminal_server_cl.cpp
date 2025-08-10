#include "terminal_server_cl.h"
#include "ntru.h"
#include "terminal_helper.h"

#define PORT "8080"

namespace terminal_server_cl {

    std::map<socket_t, std::pair<std::string, std::string>> clients;    /*clientsocket:clientname:current_server*/
    std::map<std::string, socket_t> servers;                            /*servername:serverownerClientSocket*/
    std::map<std::string, std::pair<socket_t, std::string>> joiners;    /*clientnames*/

    std::recursive_mutex mutex_clients;
    std::mutex mutex_servers;
    std::mutex mutex_joiners;

	void sockets_init()
	{
#ifdef _WIN32
        WSADATA wsaData;
        int iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (iResult != 0) {
            std::cerr << "WSAStartup failed: " << iResult << std::endl;
            exit(EXIT_FAILURE);
        }
#endif
	}

    void sockets_cleanup()
    {
#ifdef _WIN32
        WSACleanup();
#endif
    }

    void message_broadcast(const std::string& message, socket_t sender_socket)
    {
        std::string senderServer = clients[sender_socket].second;

        for (const auto& client : clients) {
            if (client.first != sender_socket && client.second.second == senderServer) {
                send(client.first, message.c_str(), message.length(), 0);
            }
        }
    }

    void client_request_join_1(const std::string& message_join, socket_t client_socket)
    {
        const char* servername;
        const char* serverpassword;

        terminal_helper::split_string_native(message_join.c_str(), ':', servername, serverpassword);

        mutex_joiners.lock();

        auto it = servers.find(servername);

        if (it != servers.end()) {
            std::string relay_msg = terminal_flags::flag_joinrequest + clients[client_socket].first + terminal_flags::flag_constant + message_join;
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

    void client_request_join_2(const std::string& message_answer)
    {
        const char* joiner_name;
        const char* after;
        std::string relay_msg;

        terminal_helper::split_string_native(message_answer.c_str(), terminal_flags::flag_constant, joiner_name, after);

        mutex_joiners.lock();

        auto it = joiners.find(joiner_name);

        if (it != joiners.end()) {
            std::string relay_msg = terminal_flags::flag_joinanswer + message_answer;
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

    void client_request_join_3(const std::string& message_pubkey)
    {
        const char* joiner_name;
        const char* after;

        terminal_helper::split_string_native(message_pubkey.c_str(), terminal_flags::flag_constant, joiner_name, after);

        mutex_joiners.lock();
        auto it = joiners.find(joiner_name);

        if (it != joiners.end()) {
            auto it_second = servers.find(it->second.second);
            if (it_second != servers.end()) {
                std::string msg_relay = terminal_flags::flag_joinpubkey + message_pubkey;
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

    void client_request_join_4(const std::string message_encrypted_keys)
    {
        const char* joiner_name;
        const char* after;

        terminal_helper::split_string_native(message_encrypted_keys.c_str(), terminal_flags::flag_constant, joiner_name, after);

        mutex_joiners.lock();

        auto it = joiners.find(joiner_name);

        if (it != joiners.end()) {
            auto it_client = clients.find(it->second.first);
            if (it_client != clients.end()) {
                it_client->second.second = it->second.second;
                std::string relay_msg = terminal_flags::flag_joinencryptedkeys + message_encrypted_keys;
                std::cout << "send joinrequest4" << std::endl;
                send(it->second.first, relay_msg.c_str(), relay_msg.length(), 0);
            }
            joiners.erase(it);
        }
        mutex_joiners.unlock();
    }

    void client_request_create(const std::string& server_name, socket_t client_socket)
    {
        mutex_servers.lock();

        servers[server_name] = client_socket;
        clients[client_socket].second = server_name;
        mutex_servers.unlock();
        send(client_socket, "SERVER CREATED SUCCESSFULLY", 27, 0);
    }

    THREAD_RETURN client_handler(void* client_socket_ptr)
    {
        socket_t client_socket = *(socket_t*)client_socket_ptr;
        delete (socket_t*)client_socket_ptr;

        //std::lock_guard<std::recursive_mutex> clientsLock(clientsMutex);

        char buffer[5000];
        int bytesReceived;
        auto it = clients.find(client_socket);

        while ((bytesReceived = recv(client_socket, buffer, sizeof(buffer), 0)) > 0) {
            buffer[bytesReceived] = '\0';

            std::cout << "Message from client " << it->second.first << " :" << buffer << std::endl;

            if (std::strstr(buffer, terminal_flags::flag_join)) {
                std::cout << "detec string" << std::endl;
                terminal_helper::remove_substring_native(buffer, terminal_flags::flag_join);
                client_request_join_1(buffer, client_socket);
            }
            else if (std::strstr(buffer, terminal_flags::flag_joinanswer)) {
                std::cout << "we in" << std::endl;
                terminal_helper::remove_substring_native(buffer, terminal_flags::flag_joinanswer);
                client_request_join_2(buffer);
            }
            else if (std::strstr(buffer, terminal_flags::flag_joinpubkey)) {
                terminal_helper::remove_substring_native(buffer, terminal_flags::flag_joinpubkey);
                client_request_join_3(buffer);
            }
            else if (std::strstr(buffer, terminal_flags::flag_joinencryptedkeys)) {
                terminal_helper::remove_substring_native(buffer, terminal_flags::flag_joinencryptedkeys);
                client_request_join_4(buffer);
            }
            else if (std::strstr(buffer, terminal_flags::flag_create)) {
                terminal_helper::remove_substring_native(buffer, terminal_flags::flag_create);
                client_request_create(buffer, client_socket);
            }
            else if (std::strstr(buffer, terminal_flags::flag_broadcast)) {
                message_broadcast(std::string(it->second.first + ": " + std::string(buffer)), client_socket);
            }
        }

        {
            clients.erase(client_socket);
        }

        CLOSESOCKET(client_socket);
        return 0;
    }

    void server_run()
    {
        sockets_init();

        struct addrinfo hints, * result;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_flags = AI_PASSIVE;

        int iResult = getaddrinfo(NULL, PORT, &hints, &result);
        if (iResult != 0) {
            std::cerr << "getaddrinfo failed: " << iResult << std::endl;
            sockets_cleanup();
            return;
        }

        socket_t ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
        if (ListenSocket == -1) {
            std::cerr << "Socket creation failed" << std::endl;
            freeaddrinfo(result);
            sockets_cleanup();
            return;
        }

        iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);
        if (iResult == -1) {
            std::cerr << "Bind failed" << std::endl;
            freeaddrinfo(result);
            CLOSESOCKET(ListenSocket);
            sockets_cleanup();
            return;
        }

        freeaddrinfo(result);

        iResult = listen(ListenSocket, SOMAXCONN);
        if (iResult == -1) {
            std::cerr << "Listen failed" << std::endl;
            CLOSESOCKET(ListenSocket);
            sockets_cleanup();
            return;
        }

        std::cout << "Server is listening on port " << PORT << std::endl;

        while (true) {
            socket_t ClientSocket = accept(ListenSocket, NULL, NULL);
            if (ClientSocket == -1) {
                std::cerr << "Accept failed" << std::endl;
                continue;
            }

            std::cout << "Client connected with socket: " << ClientSocket << std::endl;

            {
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<int> dist(0, 100000);
                std::string clientName = std::to_string(dist(gen));

                {
                    //std::lock_guard<std::recursive_mutex> lock(clientsMutex);
                    // Add client to the map
                    clients[ClientSocket] = { clientName, "general" };
                    std::cout << "Client " << clientName << " added to clients map with socket: " << ClientSocket << std::endl;
                }
            }
#ifdef _WIN32
            HANDLE threadHandle = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)client_handler, new socket_t(ClientSocket), 0, NULL);
            if (threadHandle == NULL) {
                std::cerr << "Failed to create thread for client socket: " << ClientSocket << " with error: " << GetLastError() << std::endl;
            }
            else {
                CloseHandle(threadHandle);
            }
#else
            pthread_t thread;
            pthread_create(&thread, NULL, (THREAD_FUNC)client_handler, new socket_t(ClientSocket));
            pthread_detach(thread);
#endif
        }



        CLOSESOCKET(ListenSocket);
        sockets_cleanup();
    }

    void server_start()
    {
        server_run();
    }
}
