static void send_protocol_error(WebSocket client, int status, const char *code) {
    uint8_t body[256];
    ReaperWebNativeResponse response;
    const int count = snprintf((char *)body, sizeof(body), "{\"error\":\"%s\"}", code);
    reaper_web_native_response_reset(&response, body, sizeof(body));
    response.status = status;
    (void)snprintf(response.content_type, sizeof(response.content_type), "%s", "application/json; charset=utf-8");
    if (count > 0 && (size_t)count < sizeof(body)) response.body_length = (size_t)count;
    (void)send_response(client, &response, 0);
}

static void process_connection(ReaperWebNativeServer *server, WebSocket client, const struct sockaddr_in *peer) {
    uint8_t receive_buffer[REAPER_HTTP_HEADER_BLOCK_MAX + WEB_READ_CHUNK];
    uint8_t *body = NULL;
    uint8_t *response_body = NULL;
    ReaperHttpRequestHead head;
    ReaperHttpError parse_error;
    ReaperWebNativeRequest request;
    ReaperWebNativeResponse response;
    size_t received = 0u;
    size_t header_length = 0u;
    size_t body_received = 0u;
    int head_only = 0;
    int socket_failed = 0;
#ifdef _WIN32
    {
        const DWORD timeout_ms = (DWORD)server->idle_timeout_seconds * 1000u;
        (void)setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
                         (const char *)&timeout_ms, (int)sizeof(timeout_ms));
        (void)setsockopt(client, SOL_SOCKET, SO_SNDTIMEO,
                         (const char *)&timeout_ms, (int)sizeof(timeout_ms));
    }
#else
    {
        const struct timeval timeout = {(time_t)server->idle_timeout_seconds, 0};
        (void)setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
                         &timeout, (socklen_t)sizeof(timeout));
        (void)setsockopt(client, SOL_SOCKET, SO_SNDTIMEO,
                         &timeout, (socklen_t)sizeof(timeout));
    }
#endif
    while (header_length == 0u) {
#ifdef _WIN32
        const int count = recv(client, (char *)receive_buffer + received,
                               (int)(sizeof(receive_buffer) - received), 0);
#else
        const ssize_t count = recv(client, receive_buffer + received,
                                   sizeof(receive_buffer) - received, 0);
#endif
        if (count <= 0) {
            socket_failed = 1;
            break;
        }
        received += (size_t)count;
        header_length = find_header_end(receive_buffer, received);
        if (header_length == 0u && received >= REAPER_HTTP_HEADER_BLOCK_MAX) {
            send_protocol_error(client, 431, "request_headers_too_large");
            socket_failed = 1;
            break;
        }
    }
    if (socket_failed) goto cleanup;
    if (reaper_http_parse_request_head(receive_buffer, header_length,
                                       server->max_body_bytes, &head, &parse_error) != REAPER_HTTP_OK) {
        send_protocol_error(client, parse_error.status == REAPER_HTTP_BODY_TOO_LARGE ? 413 : 400,
                            "invalid_http_request");
        goto cleanup;
    }
    if (head.content_length > server->max_body_bytes) {
        send_protocol_error(client, 413, "request_body_too_large");
        goto cleanup;
    }
    {
        size_t header_index;
        for (header_index = 0u; header_index < head.header_count; ++header_index) {
            const ReaperHttpHeader *header = &head.headers[header_index];
            if (strcasecmp(header->name, "Expect") == 0) {
                send_protocol_error(client, 417, "expectation_not_supported");
                goto cleanup;
            }
            if (strcasecmp(header->name, "Content-Encoding") == 0 &&
                strcasecmp(header->value, "identity") != 0) {
                send_protocol_error(client, 415, "content_encoding_not_supported");
                goto cleanup;
            }
        }
    }
    if (head.content_length > 0u) {
        body = (uint8_t *)malloc(head.content_length);
        if (body == NULL) {
            send_protocol_error(client, 503, "request_memory_unavailable");
            goto cleanup;
        }
        if (received > header_length) {
            body_received = received - header_length;
            if (body_received > head.content_length) body_received = head.content_length;
            memcpy(body, receive_buffer + header_length, body_received);
        }
        while (body_received < head.content_length) {
#ifdef _WIN32
            const int count = recv(client, (char *)body + body_received,
                                   (int)(head.content_length - body_received), 0);
#else
            const ssize_t count = recv(client, body + body_received,
                                       head.content_length - body_received, 0);
#endif
            if (count <= 0) {
                send_protocol_error(client, 400, "incomplete_request_body");
                goto cleanup;
            }
            body_received += (size_t)count;
        }
    }
    if (!populate_request(&head, body, head.content_length, peer, &request)) {
        send_protocol_error(client, 400, "invalid_request_target");
        goto cleanup;
    }
    response_body = (uint8_t *)malloc(server->max_response_bytes > 0u ? server->max_response_bytes : 1u);
    if (response_body == NULL) {
        send_protocol_error(client, 503, "response_memory_unavailable");
        goto cleanup;
    }
    reaper_web_native_response_reset(&response, response_body, server->max_response_bytes);
    (void)reaper_web_native_dispatch(server, &request, &response);
    head_only = strcmp(request.method, "HEAD") == 0;
    (void)send_response(client, &response, head_only);
cleanup:
    free(response_body);
    free(body);
    (void)shutdown(client, web_shutdown_both);
    web_close_socket(client);
}

#ifdef _WIN32
static DWORD WINAPI worker_main(LPVOID opaque) {
    WebWorkerArgs *args = (WebWorkerArgs *)opaque;
    process_connection(args->server, args->client, &args->peer);
    (void)active_workers_decrement(args->server);
    free(args);
    return 0;
}
#else
static void *worker_main(void *opaque) {
    WebWorkerArgs *args = (WebWorkerArgs *)opaque;
    process_connection(args->server, args->client, &args->peer);
    (void)active_workers_decrement(args->server);
    free(args);
    return NULL;
}
#endif

ReaperWebNativeStatus reaper_web_native_server_open(
    const ReaperWebNativeConfig *config,
    const ReaperWebNativeApp *application,
    ReaperWebNativeServer **out_server,
    char *error_message,
    size_t error_capacity
) {
    ReaperWebNativeServer *server = NULL;
    struct sockaddr_in address;
    WebSockLen address_length = (WebSockLen)sizeof(address);
    const char *bind_address = config != NULL && config->bind_address != NULL ? config->bind_address : "127.0.0.1";
    struct in_addr parsed_address;
    unsigned int max_workers = config != NULL && config->max_workers > 0u ? config->max_workers : REAPER_WEB_NATIVE_DEFAULT_WORKERS;
    if (out_server != NULL) *out_server = NULL;
    if (out_server == NULL || config == NULL || config->database_path == NULL || config->database_path[0] == '\0' ||
        strcmp(config->database_path, ":memory:") == 0 ||
        max_workers > 256u || (config->max_body_bytes > 16u * 1024u * 1024u) ||
        (config->max_response_bytes > REAPER_WEB_NATIVE_DEFAULT_RESPONSE_BYTES * 4u) ||
        (config->idle_timeout_seconds > 300u) ||
        (config->bearer_token != NULL && (bounded_string_length(config->bearer_token, 1025u) < 16u ||
                                           bounded_string_length(config->bearer_token, 1025u) > 1024u)) ||
        inet_pton(AF_INET, bind_address, &parsed_address) != 1 || !validate_app(application, error_message, error_capacity)) {
        set_error(error_message, error_capacity, "invalid native web server configuration or application ABI");
        return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    }
    server = (ReaperWebNativeServer *)calloc(1u, sizeof(*server));
    if (server == NULL) {
        set_error(error_message, error_capacity, "cannot allocate native web server");
        return REAPER_WEB_NATIVE_OUT_OF_MEMORY;
    }
    server->listener = WEB_INVALID_SOCKET;
    server->database_path = copy_string(config->database_path);
    server->bearer_token = copy_string(config->bearer_token);
    server->trusted_proxy_cidr = copy_string(config->trusted_proxy_cidr);
    if (server->database_path == NULL || (config->bearer_token != NULL && server->bearer_token == NULL) ||
        (config->trusted_proxy_cidr != NULL && server->trusted_proxy_cidr == NULL)) {
        set_error(error_message, error_capacity, "cannot copy native web server configuration");
        free(server->database_path); free(server->bearer_token); free(server->trusted_proxy_cidr); free(server);
        return REAPER_WEB_NATIVE_OUT_OF_MEMORY;
    }
    server->max_body_bytes = config->max_body_bytes > 0u ? config->max_body_bytes : REAPER_WEB_NATIVE_DEFAULT_BODY_BYTES;
    server->max_response_bytes = config->max_response_bytes > 0u ? config->max_response_bytes : REAPER_WEB_NATIVE_DEFAULT_RESPONSE_BYTES;
    server->max_workers = max_workers;
    server->idle_timeout_seconds = config->idle_timeout_seconds > 0u ? config->idle_timeout_seconds : 15u;
    server->cookie_secure = config->cookie_secure != 0;
    server->application = application;
    server->context.database_path = server->database_path;
    server->context.cookie_secure = server->cookie_secure;
    server->bind_is_loopback = is_loopback_address(parsed_address.s_addr);
    if (!server->bind_is_loopback) {
        if (!parse_ipv4_cidr(config->trusted_proxy_cidr, &server->proxy_network, &server->proxy_mask)) {
            set_error(error_message, error_capacity, "non-loopback binds require a valid --trusted-proxy-cidr allowlist");
            reaper_web_native_server_close(&server);
            return REAPER_WEB_NATIVE_AUTH_ERROR;
        }
        server->has_proxy_network = 1;
    }
#ifdef _WIN32
    {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            set_error(error_message, error_capacity, "Winsock initialization failed");
            reaper_web_native_server_close(&server);
            return REAPER_WEB_NATIVE_IO_ERROR;
        }
        server->winsock_started = 1;
    }
#endif
    server->listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server->listener == WEB_INVALID_SOCKET) {
        set_error(error_message, error_capacity, "cannot create native web listener socket");
        reaper_web_native_server_close(&server);
        return REAPER_WEB_NATIVE_IO_ERROR;
    }
    {
        int reuse = 1;
        (void)setsockopt(server->listener, SOL_SOCKET, SO_REUSEADDR,
#ifdef _WIN32
                         (const char *)&reuse,
                         (int)sizeof(reuse)
#else
                         &reuse,
                         (socklen_t)sizeof(reuse)
#endif
        );
    }
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr = parsed_address;
    address.sin_port = htons(config->port);
    if (bind(server->listener, (struct sockaddr *)&address, (int)sizeof(address)) != 0 ||
        listen(server->listener, (int)(max_workers * 4u)) != 0 ||
        getsockname(server->listener, (struct sockaddr *)&address, &address_length) != 0) {
        set_error(error_message, error_capacity, "cannot bind or listen on the requested native web address");
        reaper_web_native_server_close(&server);
        return REAPER_WEB_NATIVE_IO_ERROR;
    }
    server->port = ntohs(address.sin_port);
    {
        const ReaperWebNativeStatus schema_status = session_schema(&server->context);
        if (schema_status != REAPER_WEB_NATIVE_OK) {
            set_error(error_message, error_capacity, "cannot initialize the native web session database");
            reaper_web_native_server_close(&server);
            return schema_status;
        }
    }
    if (application->initialize != NULL &&
        application->initialize(&server->context, application->application_data,
                                error_message, error_capacity) != 0) {
        if (error_message != NULL && error_message[0] == '\0') set_error(error_message, error_capacity, "native application initialization failed");
        reaper_web_native_server_close(&server);
        return REAPER_WEB_NATIVE_INTERNAL_ERROR;
    }
    server->application_initialized = 1;
    *out_server = server;
    return REAPER_WEB_NATIVE_OK;
}

uint16_t reaper_web_native_server_port(const ReaperWebNativeServer *server) {
    return server != NULL ? server->port : 0u;
}

ReaperWebNativeStatus reaper_web_native_server_run(
    ReaperWebNativeServer *server,
    const volatile int *stop_flag,
    char *error_message,
    size_t error_capacity
) {
    int64_t next_cleanup;
    ReaperWebNativeStatus result = REAPER_WEB_NATIVE_OK;
    if (server == NULL || server->listener == WEB_INVALID_SOCKET) return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    next_cleanup = current_epoch_seconds() + INT64_C(60);
    while (stop_flag == NULL || *stop_flag == 0) {
        if (current_epoch_seconds() >= next_cleanup) {
            size_t deleted_sessions = 0u;
            (void)reaper_web_native_sessions_cleanup(&server->context, &deleted_sessions);
            next_cleanup = current_epoch_seconds() + INT64_C(60);
        }
        fd_set read_set;
        struct timeval timeout;
        int selected;
        FD_ZERO(&read_set);
        FD_SET(server->listener, &read_set);
        timeout.tv_sec = 0;
        timeout.tv_usec = 250000;
#ifdef _WIN32
        selected = select(0, &read_set, NULL, NULL, &timeout);
#else
        selected = select(server->listener + 1, &read_set, NULL, NULL, &timeout);
#endif
        if (selected == 0) continue;
        if (selected < 0) {
#ifdef _WIN32
            if (WSAGetLastError() == WSAEINTR) continue;
#else
            if (errno == EINTR) continue;
#endif
            set_error(error_message, error_capacity, "native web listener select failed");
            result = REAPER_WEB_NATIVE_IO_ERROR;
            break;
        }
        {
            struct sockaddr_in peer;
            WebSockLen peer_length = (WebSockLen)sizeof(peer);
            WebSocket client = accept(server->listener, (struct sockaddr *)&peer, &peer_length);
            WebWorkerArgs *args;
            unsigned int active;
            if (client == WEB_INVALID_SOCKET) {
#ifdef _WIN32
                if (WSAGetLastError() == WSAEINTR) continue;
#else
                if (errno == EINTR) continue;
#endif
                continue;
            }
            if (!peer_is_trusted(server, &peer)) {
                send_protocol_error(client, 403, "untrusted_proxy_peer");
                (void)shutdown(client, web_shutdown_both);
                web_close_socket(client);
                continue;
            }
            active = active_workers_load(server);
            if (active >= server->max_workers) {
                send_protocol_error(client, 503, "worker_capacity_reached");
                (void)shutdown(client, web_shutdown_both);
                web_close_socket(client);
                continue;
            }
            args = (WebWorkerArgs *)malloc(sizeof(*args));
            if (args == NULL) {
                send_protocol_error(client, 503, "worker_memory_unavailable");
                (void)shutdown(client, web_shutdown_both);
                web_close_socket(client);
                continue;
            }
            args->server = server;
            args->client = client;
            args->peer = peer;
            (void)active_workers_increment(server);
#ifdef _WIN32
            {
                HANDLE thread = CreateThread(NULL, 0u, worker_main, args, 0u, NULL);
                if (thread == NULL) {
                    active_workers_decrement(server);
                    free(args);
                    send_protocol_error(client, 503, "worker_start_failed");
                    (void)shutdown(client, web_shutdown_both);
                    web_close_socket(client);
                } else {
                    (void)CloseHandle(thread);
                }
            }
#else
            {
                pthread_t thread;
                if (pthread_create(&thread, NULL, worker_main, args) != 0) {
                    active_workers_decrement(server);
                    free(args);
                    send_protocol_error(client, 503, "worker_start_failed");
                    (void)shutdown(client, SHUT_RDWR);
                    web_close_socket(client);
                } else {
                    (void)pthread_detach(thread);
                }
            }
#endif
        }
    }
    while (active_workers_load(server) > 0u) {
#ifdef _WIN32
        Sleep(10u);
#else
        const struct timespec delay = {0, 10000000L};
        (void)nanosleep(&delay, NULL);
#endif
    }
    return result;
}

void reaper_web_native_server_close(ReaperWebNativeServer **server_pointer) {
    ReaperWebNativeServer *server;
    if (server_pointer == NULL || *server_pointer == NULL) return;
    server = *server_pointer;
    if (server->application_initialized && server->application != NULL && server->application->shutdown != NULL) {
        server->application->shutdown(&server->context, server->application->application_data);
    }
    if (server->listener != WEB_INVALID_SOCKET) {
        (void)shutdown(server->listener, web_shutdown_both);
        web_close_socket(server->listener);
        server->listener = WEB_INVALID_SOCKET;
    }
#ifdef _WIN32
    if (server->winsock_started) (void)WSACleanup();
#endif
    free(server->database_path);
    free(server->bearer_token);
    free(server->trusted_proxy_cidr);
    free(server);
    *server_pointer = NULL;
}
