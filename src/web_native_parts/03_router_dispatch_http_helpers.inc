static int route_match(
    const char *pattern,
    const char *path,
    ReaperWebNativeRequest *request
) {
    const char *pattern_cursor = pattern;
    const char *path_cursor = path;
    request->param_count = 0u;
    while (*pattern_cursor != '\0' || *path_cursor != '\0') {
        const char *pattern_end = strchr(pattern_cursor, '/');
        const char *path_end = strchr(path_cursor, '/');
        size_t pattern_length = pattern_end != NULL ? (size_t)(pattern_end - pattern_cursor) : strlen(pattern_cursor);
        size_t path_length = path_end != NULL ? (size_t)(path_end - path_cursor) : strlen(path_cursor);
        if (pattern_length >= 3u && pattern_cursor[0] == '{' && pattern_cursor[pattern_length - 1u] == '}') {
            const size_t name_length = pattern_length - 2u;
            ReaperWebNativePathParam *param;
            if (name_length == 0u || name_length >= sizeof(request->params[0].name) ||
                path_length == 0u || path_length >= sizeof(request->params[0].value) ||
                request->param_count >= REAPER_WEB_NATIVE_MAX_ROUTE_PARAMS) return 0;
            param = &request->params[request->param_count++];
            memcpy(param->name, pattern_cursor + 1u, name_length);
            param->name[name_length] = '\0';
            memcpy(param->value, path_cursor, path_length);
            param->value[path_length] = '\0';
        } else if (pattern_length != path_length || memcmp(pattern_cursor, path_cursor, pattern_length) != 0) {
            return 0;
        }
        if (pattern_end == NULL || path_end == NULL) return pattern_end == NULL && path_end == NULL;
        pattern_cursor = pattern_end + 1;
        path_cursor = path_end + 1;
    }
    return 1;
}

static const ReaperWebNativeRoute *find_route(
    const ReaperWebNativeServer *server,
    ReaperWebNativeRequest *request,
    int *head_only
) {
    size_t index;
    const char *method = request->method;
    *head_only = 0;
    for (index = 0u; index < server->application->route_count; ++index) {
        const ReaperWebNativeRoute *route = &server->application->routes[index];
        if (strcmp(route->method, method) == 0 &&
            route_match(route->path_pattern, request->path, request)) return route;
    }
    if (strcmp(method, "HEAD") == 0) {
        for (index = 0u; index < server->application->route_count; ++index) {
            const ReaperWebNativeRoute *route = &server->application->routes[index];
            if (strcmp(route->method, "GET") == 0 &&
                route_match(route->path_pattern, request->path, request)) {
                *head_only = 1;
                return route;
            }
        }
    }
    return NULL;
}

static int route_path_exists(const ReaperWebNativeServer *server, const char *path) {
    size_t index;
    ReaperWebNativeRequest probe;
    memset(&probe, 0, sizeof(probe));
    for (index = 0u; index < server->application->route_count; ++index) {
        if (route_match(server->application->routes[index].path_pattern, path, &probe)) return 1;
    }
    return 0;
}

static void response_error(
    ReaperWebNativeResponse *response,
    int status,
    const char *code
) {
    char payload[512];
    const int length = snprintf(payload, sizeof(payload), "{\"error\":\"%s\"}", code);
    response->status = status;
    (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "application/json; charset=utf-8");
    response->body_length = 0u;
    response->header_count = 0u;
    if (length > 0 && (size_t)length < sizeof(payload)) {
        (void)reaper_web_native_response_write(response, payload, (size_t)length);
    }
}

ReaperWebNativeStatus reaper_web_native_dispatch(
    ReaperWebNativeServer *server,
    ReaperWebNativeRequest *request,
    ReaperWebNativeResponse *response
) {
    const ReaperWebNativeRoute *route;
    const char *authorization;
    int head_only;
    int handler_result;
    char error_message[256];
    size_t index;
    if (server == NULL || request == NULL || response == NULL || request->method[0] == '\0' ||
        request->path[0] != '/' || request->header_count > REAPER_WEB_NATIVE_MAX_HEADERS ||
        request->body_length > server->max_body_bytes ||
        (request->body_length > 0u && request->body == NULL) ||
        bounded_string_length(request->method, sizeof(request->method)) >= sizeof(request->method) ||
        bounded_string_length(request->path, sizeof(request->path)) >= sizeof(request->path)) {
        return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
    }
    for (index = 0u; index < request->header_count; ++index) {
        const ReaperWebNativeHeader *header = &request->headers[index];
        const size_t name_length = bounded_string_length(header->name, sizeof(header->name));
        const size_t value_length = bounded_string_length(header->value, sizeof(header->value));
        size_t previous;
        if (name_length == 0u || name_length >= sizeof(header->name) ||
            value_length >= sizeof(header->value) ||
            !header_name_valid(header->name) || !header_value_valid(header->value)) {
            return REAPER_WEB_NATIVE_INVALID_ARGUMENT;
        }
        for (previous = 0u; previous < index; ++previous) {
            if (strcasecmp(request->headers[previous].name, header->name) == 0 &&
                (strcasecmp(header->name, "Authorization") == 0 ||
                 strcasecmp(header->name, "Cookie") == 0 ||
                 strcasecmp(header->name, "Host") == 0 ||
                 strcasecmp(header->name, "Content-Length") == 0 ||
                 strcasecmp(header->name, "Transfer-Encoding") == 0)) {
                return REAPER_WEB_NATIVE_PROTOCOL_ERROR;
            }
        }
    }
    if (strcmp(request->method, "OPTIONS") == 0 && route_path_exists(server, request->path)) {
        char allow[1024];
        size_t used = 0u;
        int has_get = 0;
        for (index = 0u; index < server->application->route_count; ++index) {
            ReaperWebNativeRequest probe = *request;
            const ReaperWebNativeRoute *candidate = &server->application->routes[index];
            if (!route_match(candidate->path_pattern, request->path, &probe)) continue;
            if (strcmp(candidate->method, "GET") == 0) has_get = 1;
            if (used > 0u) {
                const int separator = snprintf(allow + used, sizeof(allow) - used, ", ");
                if (separator < 0 || (size_t)separator >= sizeof(allow) - used) break;
                used += (size_t)separator;
            }
            {
                const int copied = snprintf(allow + used, sizeof(allow) - used, "%s", candidate->method);
                if (copied < 0 || (size_t)copied >= sizeof(allow) - used) break;
                used += (size_t)copied;
            }
        }
        if (has_get && used < sizeof(allow)) {
            const int copied = snprintf(allow + used, sizeof(allow) - used, "%sHEAD", used > 0u ? ", " : "");
            if (copied > 0 && (size_t)copied < sizeof(allow) - used) used += (size_t)copied;
        }
        if (used < sizeof(allow)) (void)snprintf(allow + used, sizeof(allow) - used, "%sOPTIONS", used > 0u ? ", " : "");
        response->status = 204;
        response->body_length = 0u;
        (void)snprintf(response->content_type, sizeof(response->content_type), "%s", "text/plain; charset=utf-8");
        (void)reaper_web_native_response_add_header(response, "Allow", allow);
        return REAPER_WEB_NATIVE_OK;
    }
    route = find_route(server, request, &head_only);
    if (route == NULL) {
        response_error(response, route_path_exists(server, request->path) ? 405 : 404,
                       route_path_exists(server, request->path) ? "method_not_allowed" : "route_not_found");
        return REAPER_WEB_NATIVE_ROUTE_NOT_FOUND;
    }
    if (request->body_length > route->max_body_bytes) {
        response_error(response, 413, "route_body_limit_exceeded");
        return REAPER_WEB_NATIVE_LIMIT_ERROR;
    }
    if ((route->flags & REAPER_WEB_NATIVE_ROUTE_BEARER) != 0u) {
        authorization = header_find(request, "Authorization");
        if (server->bearer_token == NULL || authorization == NULL ||
            strncasecmp(authorization, "Bearer ", 7u) != 0 ||
            !constant_time_equal(authorization + 7u, server->bearer_token)) {
            response_error(response, server->bearer_token == NULL ? 503 : 401,
                           server->bearer_token == NULL ? "bearer_auth_not_configured" : "authentication_required");
            if (server->bearer_token != NULL) {
                (void)reaper_web_native_response_add_header(response, "WWW-Authenticate", "Bearer");
            }
            return REAPER_WEB_NATIVE_AUTH_ERROR;
        }
    }
    error_message[0] = '\0';
    handler_result = route->handler(&server->context, request, response,
                                    server->application->application_data,
                                    error_message, sizeof(error_message));
    if (handler_result != 0) {
        response_error(response, 500, "application_handler_failed");
        return REAPER_WEB_NATIVE_INTERNAL_ERROR;
    }
    if (response->status < 200 || response->status > 599 ||
        response->header_count > REAPER_WEB_NATIVE_MAX_HEADERS ||
        response->body_length > response->body_capacity ||
        (response->body_length > 0u && response->body == NULL) ||
        bounded_string_length(response->content_type, sizeof(response->content_type)) >= sizeof(response->content_type) ||
        !header_value_valid(response->content_type)) {
        response_error(response, 500, "invalid_application_response");
        return REAPER_WEB_NATIVE_INTERNAL_ERROR;
    }
    if ((route->flags & REAPER_WEB_NATIVE_ROUTE_NO_STORE) != 0u) {
        int cache_control_found = 0;
        for (index = 0u; index < response->header_count; ++index) {
            if (strcasecmp(response->headers[index].name, "Cache-Control") == 0) {
                (void)snprintf(response->headers[index].value,
                               sizeof(response->headers[index].value), "%s", "no-store");
                cache_control_found = 1;
                break;
            }
        }
        if (!cache_control_found) {
            (void)reaper_web_native_response_add_header(response, "Cache-Control", "no-store");
        }
    }
    (void)head_only;
    return REAPER_WEB_NATIVE_OK;
}

static int validate_app(const ReaperWebNativeApp *application, char *error_message, size_t error_capacity) {
    size_t index;
    if (application == NULL || application->abi_version != REAPER_WEB_NATIVE_ABI_VERSION ||
        application->name == NULL || bounded_string_length(application->name, 129u) == 0u ||
        bounded_string_length(application->name, 129u) > 128u || application->routes == NULL ||
        application->route_count == 0u || application->route_count > 256u) {
        set_error(error_message, error_capacity, "application descriptor is missing or has an unsupported ABI");
        return 0;
    }
    for (index = 0u; index < application->route_count; ++index) {
        const ReaperWebNativeRoute *route = &application->routes[index];
        size_t previous;
        if (route->method == NULL || route->path_pattern == NULL || route->handler == NULL ||
            route->path_pattern[0] != '/' || strlen(route->path_pattern) > REAPER_WEB_NATIVE_MAX_PATH ||
            strstr(route->path_pattern, "//") != NULL || strchr(route->path_pattern, '?') != NULL ||
            strchr(route->path_pattern, '#') != NULL || strchr(route->path_pattern, '\\') != NULL ||
            (route->flags & (uint32_t)~(uint32_t)(REAPER_WEB_NATIVE_ROUTE_BEARER | REAPER_WEB_NATIVE_ROUTE_NO_STORE)) != 0u ||
            route->max_body_bytes > 16u * 1024u * 1024u) {
            set_error(error_message, error_capacity, "application contains an invalid route descriptor");
            return 0;
        }
        if (strcmp(route->method, "GET") != 0 && strcmp(route->method, "HEAD") != 0 &&
            strcmp(route->method, "POST") != 0 && strcmp(route->method, "PUT") != 0 &&
            strcmp(route->method, "PATCH") != 0 && strcmp(route->method, "DELETE") != 0) {
            set_error(error_message, error_capacity, "application route uses an unsupported method");
            return 0;
        }
        {
            const char *cursor = route->path_pattern;
            while (*cursor != '\0') {
                if (*cursor == '{') {
                    const char *end = strchr(cursor + 1, '}');
                    const char *name;
                    if (end == NULL || end == cursor + 1 ||
                        !(ascii_alphanumeric((unsigned char)cursor[1]) || cursor[1] == '_') ||
                        (cursor[1] >= '0' && cursor[1] <= '9')) {
                        set_error(error_message, error_capacity, "route parameter syntax is invalid");
                        return 0;
                    }
                    for (name = cursor + 2; name < end; ++name) {
                        if (!(ascii_alphanumeric((unsigned char)*name) || *name == '_')) {
                            set_error(error_message, error_capacity, "route parameter name is invalid");
                            return 0;
                        }
                    }
                    cursor = end + 1;
                    continue;
                }
                ++cursor;
            }
        }
        for (previous = 0u; previous < index; ++previous) {
            if (strcmp(application->routes[previous].method, route->method) == 0 &&
                strcmp(application->routes[previous].path_pattern, route->path_pattern) == 0) {
                set_error(error_message, error_capacity, "application route table contains a duplicate method/path pair");
                return 0;
            }
        }
    }
    return 1;
}

static int socket_send_all(WebSocket client, const void *data, size_t length) {
    const char *cursor = (const char *)data;
    while (length > 0u) {
#ifdef _WIN32
        const int chunk = length > (size_t)INT_MAX ? INT_MAX : (int)length;
        const int sent = send(client, cursor, chunk, 0);
#else
        const size_t chunk = length > (size_t)INT_MAX ? (size_t)INT_MAX : length;
        const ssize_t sent = send(client, cursor, chunk, 0);
#endif
        if (sent > 0) {
            cursor += (size_t)sent;
            length -= (size_t)sent;
        } else if (sent < 0 &&
#ifdef _WIN32
                   WSAGetLastError() == WSAEINTR
#else
                   errno == EINTR
#endif
        ) {
            continue;
        } else {
            return 0;
        }
    }
    return 1;
}

static const char *reason_phrase(int status) {
    switch (status) {
    case 200: return "OK";
    case 201: return "Created";
    case 202: return "Accepted";
    case 204: return "No Content";
    case 301: return "Moved Permanently";
    case 302: return "Found";
    case 303: return "See Other";
    case 304: return "Not Modified";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 408: return "Request Timeout";
    case 413: return "Content Too Large";
    case 431: return "Request Header Fields Too Large";
    case 500: return "Internal Server Error";
    case 503: return "Service Unavailable";
    default: return "Response";
    }
}

static int send_response(WebSocket client, const ReaperWebNativeResponse *response, int head_only) {
    char header_block[WEB_RESPONSE_HEADER_BLOCK];
    size_t used = 0u;
    size_t index;
    int written;
    const size_t body_length = response->status == 204 || response->status == 304 ? 0u : response->body_length;
    int has_cache_control = 0;
    if (response->header_count > REAPER_WEB_NATIVE_MAX_HEADERS ||
        response->body_length > response->body_capacity ||
        (response->body_length > 0u && response->body == NULL) ||
        bounded_string_length(response->content_type, sizeof(response->content_type)) >= sizeof(response->content_type) ||
        !header_value_valid(response->content_type)) return 0;
    written = snprintf(header_block, sizeof(header_block), "HTTP/1.1 %d %s\r\n", response->status, reason_phrase(response->status));
    if (written < 0 || (size_t)written >= sizeof(header_block)) return 0;
    used = (size_t)written;
    written = snprintf(header_block + used, sizeof(header_block) - used,
                       "Content-Type: %s\r\nX-Content-Type-Options: nosniff\r\nContent-Length: %zu\r\nConnection: close\r\n",
                       response->content_type[0] ? response->content_type : "application/octet-stream", body_length);
    if (written < 0 || (size_t)written >= sizeof(header_block) - used) return 0;
    used += (size_t)written;
    for (index = 0u; index < response->header_count; ++index) {
        const ReaperWebNativeHeader *header = &response->headers[index];
        if (bounded_string_length(header->name, sizeof(header->name)) >= sizeof(header->name) ||
            bounded_string_length(header->value, sizeof(header->value)) >= sizeof(header->value) ||
            !header_name_valid(header->name) || !header_value_valid(header->value) ||
            strcasecmp(header->name, "Content-Length") == 0 ||
            strcasecmp(header->name, "Transfer-Encoding") == 0 ||
            strcasecmp(header->name, "Connection") == 0 ||
            strcasecmp(header->name, "Content-Type") == 0) return 0;
        if (strcasecmp(header->name, "Cache-Control") == 0) has_cache_control = 1;
        written = snprintf(header_block + used, sizeof(header_block) - used,
                           "%s: %s\r\n", header->name, header->value);
        if (written < 0 || (size_t)written >= sizeof(header_block) - used) return 0;
        used += (size_t)written;
    }
    if (!has_cache_control) {
        written = snprintf(header_block + used, sizeof(header_block) - used, "Cache-Control: no-store\r\n");
        if (written < 0 || (size_t)written >= sizeof(header_block) - used) return 0;
        used += (size_t)written;
    }
    if (used + 2u > sizeof(header_block)) return 0;
    header_block[used++] = '\r';
    header_block[used++] = '\n';
    if (!socket_send_all(client, header_block, used)) return 0;
    if (!head_only && body_length > 0u) return socket_send_all(client, response->body, body_length);
    return 1;
}

static size_t find_header_end(const uint8_t *bytes, size_t length) {
    size_t index;
    if (length < 4u) return 0u;
    for (index = 0u; index <= length - 4u; ++index) {
        if (bytes[index] == '\r' && bytes[index + 1u] == '\n' &&
            bytes[index + 2u] == '\r' && bytes[index + 3u] == '\n') return index + 4u;
    }
    return 0u;
}

static int populate_request(
    const ReaperHttpRequestHead *head,
    const uint8_t *body,
    size_t body_length,
    const struct sockaddr_in *peer,
    ReaperWebNativeRequest *request
) {
    const char *question;
    size_t path_length;
    size_t query_length;
    size_t index;
    memset(request, 0, sizeof(*request));
    if (head->request_line.method_bytes >= sizeof(request->method) ||
        head->request_line.target_bytes >= sizeof(request->target)) return 0;
    memcpy(request->method, head->request_line.method, head->request_line.method_bytes + 1u);
    memcpy(request->target, head->request_line.target, head->request_line.target_bytes + 1u);
    question = strchr(request->target, '?');
    path_length = question != NULL ? (size_t)(question - request->target) : strlen(request->target);
    query_length = question != NULL ? strlen(question + 1) : 0u;
    if (path_length == 0u || path_length > REAPER_WEB_NATIVE_MAX_PATH ||
        query_length > REAPER_WEB_NATIVE_MAX_QUERY || strchr(request->target, '#') != NULL) return 0;
    memcpy(request->path, request->target, path_length);
    request->path[path_length] = '\0';
    if (question != NULL) memcpy(request->query, question + 1, query_length + 1u);
    request->body = body;
    request->body_length = body_length;
    if (inet_ntop(AF_INET, &peer->sin_addr, request->remote_address, sizeof(request->remote_address)) == NULL) {
        (void)snprintf(request->remote_address, sizeof(request->remote_address), "%s", "unknown");
    }
    request->header_count = head->header_count;
    for (index = 0u; index < head->header_count; ++index) {
        (void)snprintf(request->headers[index].name, sizeof(request->headers[index].name), "%s", head->headers[index].name);
        (void)snprintf(request->headers[index].value, sizeof(request->headers[index].value), "%s", head->headers[index].value);
    }
    parse_session_cookie(request);
    return 1;
}
