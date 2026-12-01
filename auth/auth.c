#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <wchar.h>
#else
#include <curl/curl.h>
#include <strings.h>
#endif

static int is_valid_bearer_token(const char *token)
{
    const unsigned char *character = (const unsigned char *)token;

    if (token == NULL || token[0] == '\0') {
        return 0;
    }

    for (; *character != '\0'; ++character) {
        if (!((*character >= 'A' && *character <= 'Z') ||
              (*character >= 'a' && *character <= 'z') ||
              (*character >= '0' && *character <= '9')) &&
            *character != '-' && *character != '.' && *character != '_' &&
            *character != '~' && *character != '+' && *character != '/' &&
            *character != '=') {
            return 0;
        }
    }

    return 1;
}

#ifdef _WIN32
static wchar_t *utf8_to_wide(const char *text)
{
    int length;
    wchar_t *wide_text;

    length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    if (length == 0) {
        return NULL;
    }

    wide_text = (wchar_t *)malloc((size_t)length * sizeof(*wide_text));
    if (wide_text == NULL ||
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1,
                            wide_text, length) == 0) {
        free(wide_text);
        return NULL;
    }

    return wide_text;
}

static int is_local_host(const wchar_t *host)
{
    return _wcsicmp(host, L"localhost") == 0 ||
           _wcsicmp(host, L"127.0.0.1") == 0 ||
           _wcsicmp(host, L"::1") == 0 ||
           _wcsicmp(host, L"[::1]") == 0;
}

static int request_api(const char *url, const char *token)
{
    int exit_code = 1;
    wchar_t *wide_url = NULL;
    wchar_t *wide_token = NULL;
    wchar_t *host = NULL;
    wchar_t *path = NULL;
    wchar_t *headers = NULL;
    HINTERNET session = NULL;
    HINTERNET connection = NULL;
    HINTERNET request = NULL;
    URL_COMPONENTS parts;
    DWORD disable_redirects = WINHTTP_DISABLE_REDIRECTS;
    DWORD status = 0;
    DWORD status_size = sizeof(status);
    DWORD bytes_read;
    DWORD path_length;
    DWORD extra_length;
    size_t token_length;

    wide_url = utf8_to_wide(url);
    wide_token = utf8_to_wide(token);
    if (wide_url == NULL || wide_token == NULL) {
        fprintf(stderr, "Error: URL or token is not valid UTF-8.\n");
        goto cleanup;
    }

    memset(&parts, 0, sizeof(parts));
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = (DWORD)-1;
    parts.dwHostNameLength = (DWORD)-1;
    parts.dwUrlPathLength = (DWORD)-1;
    parts.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(wide_url, 0, 0, &parts) ||
        (parts.nScheme != INTERNET_SCHEME_HTTPS &&
         parts.nScheme != INTERNET_SCHEME_HTTP)) {
        fprintf(stderr, "Error: API endpoint must be an absolute HTTP(S) URL.\n");
        goto cleanup;
    }

    host = (wchar_t *)malloc(((size_t)parts.dwHostNameLength + 1) * sizeof(*host));
    if (host == NULL) {
        fprintf(stderr, "Error: unable to allocate API host.\n");
        goto cleanup;
    }
    wmemcpy(host, parts.lpszHostName, parts.dwHostNameLength);
    host[parts.dwHostNameLength] = L'\0';
    if (parts.nScheme == INTERNET_SCHEME_HTTP && !is_local_host(host)) {
        fprintf(stderr, "Error: use HTTPS (HTTP is allowed only for localhost).\n");
        goto cleanup;
    }

    path_length = parts.dwUrlPathLength;
    extra_length = parts.dwExtraInfoLength;
    if (path_length == 0) {
        path_length = 1;
    }
    path = (wchar_t *)malloc(((size_t)path_length + extra_length + 1) * sizeof(*path));
    if (path == NULL) {
        fprintf(stderr, "Error: unable to allocate request path.\n");
        goto cleanup;
    }
    if (parts.dwUrlPathLength == 0) {
        path[0] = L'/';
    } else {
        wmemcpy(path, parts.lpszUrlPath, parts.dwUrlPathLength);
    }
    if (extra_length != 0) {
        wmemcpy(path + path_length, parts.lpszExtraInfo, extra_length);
    }
    path[path_length + extra_length] = L'\0';

    token_length = wcslen(wide_token);
    headers = (wchar_t *)malloc((token_length + 64) * sizeof(*headers));
    if (headers == NULL ||
        swprintf(headers, token_length + 64,
                 L"Authorization: Bearer %ls\r\nAccept: application/json\r\n",
                 wide_token) < 0) {
        fprintf(stderr, "Error: unable to prepare request headers.\n");
        goto cleanup;
    }

    session = WinHttpOpen(L"mdcompiler-auth/1.0",
                          WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                          WINHTTP_NO_PROXY_NAME,
                          WINHTTP_NO_PROXY_BYPASS,
                          0);
    if (session == NULL) {
        fprintf(stderr, "Error: could not initialize WinHTTP.\n");
        goto cleanup;
    }
    WinHttpSetTimeouts(session, 10000, 10000, 10000, 30000);

    connection = WinHttpConnect(session, host, parts.nPort, 0);
    if (connection == NULL) {
        fprintf(stderr, "Error: could not connect to the API host.\n");
        goto cleanup;
    }

    request = WinHttpOpenRequest(
        connection, L"GET", path, NULL, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (request == NULL) {
        fprintf(stderr, "Error: could not initialize the API request.\n");
        goto cleanup;
    }
    if (!WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE,
                          &disable_redirects, sizeof(disable_redirects))) {
        fprintf(stderr, "Error: could not disable HTTP redirects.\n");
        goto cleanup;
    }
    if (!WinHttpSendRequest(request, headers, (DWORD)-1,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL)) {
        fprintf(stderr, "Error: the API request failed.\n");
        goto cleanup;
    }

    if (!WinHttpQueryHeaders(request,
                             WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX,
                             &status, &status_size, WINHTTP_NO_HEADER_INDEX)) {
        fprintf(stderr, "Error: could not read the API response status.\n");
        goto cleanup;
    }

    fprintf(stderr, "HTTP status: %lu\n", (unsigned long)status);
    do {
        char buffer[4096];
        bytes_read = 0;
        if (!WinHttpReadData(request, buffer, sizeof(buffer), &bytes_read)) {
            fprintf(stderr, "Error: could not read the API response.\n");
            goto cleanup;
        }
        if (bytes_read != 0 &&
            fwrite(buffer, 1, bytes_read, stdout) != bytes_read) {
            fprintf(stderr, "Error: could not write the API response.\n");
            goto cleanup;
        }
    } while (bytes_read != 0);

    exit_code = status >= 200 && status < 300 ? 0 : 1;

cleanup:
    if (request != NULL) {
        WinHttpCloseHandle(request);
    }
    if (connection != NULL) {
        WinHttpCloseHandle(connection);
    }
    if (session != NULL) {
        WinHttpCloseHandle(session);
    }
    free(headers);
    free(path);
    free(host);
    free(wide_token);
    free(wide_url);
    return exit_code;
}
#else
static int is_local_host(const char *host)
{
    return strcasecmp(host, "localhost") == 0 ||
           strcmp(host, "127.0.0.1") == 0 ||
           strcmp(host, "::1") == 0;
}

static int is_secure_api_url(const char *url)
{
    const char *authority;
    const char *authority_end;
    const char *host;
    size_t host_length;
    int is_https;

    if (strncasecmp(url, "https://", 8) == 0) {
        authority = url + 8;
        is_https = 1;
    } else if (strncasecmp(url, "http://", 7) == 0) {
        authority = url + 7;
        is_https = 0;
    } else {
        return 0;
    }

    authority_end = strpbrk(authority, "/?#");
    if (authority_end == NULL) {
        authority_end = authority + strlen(authority);
    }
    if (authority == authority_end ||
        memchr(authority, '@', (size_t)(authority_end - authority)) != NULL) {
        return 0;
    }

    host = authority;
    if (*host == '[') {
        const char *closing_bracket =
            memchr(host, ']', (size_t)(authority_end - host));
        if (closing_bracket == NULL) {
            return 0;
        }
        host_length = (size_t)(closing_bracket - host - 1);
        ++host;
    } else {
        const char *host_end = memchr(host, ':', (size_t)(authority_end - host));
        if (host_end == NULL) {
            host_end = authority_end;
        }
        host_length = (size_t)(host_end - host);
    }

    if (host_length == 0) {
        return 0;
    }
    if (is_https) {
        return 1;
    }

    {
        char host_copy[256];
        if (host_length >= sizeof(host_copy)) {
            return 0;
        }
        memcpy(host_copy, host, host_length);
        host_copy[host_length] = '\0';
        return is_local_host(host_copy);
    }
}

static size_t write_response(char *data, size_t size, size_t count, void *context)
{
    size_t bytes = size * count;
    FILE *output = (FILE *)context;
    return fwrite(data, 1, bytes, output);
}

static int request_api(const char *url, const char *token)
{
    CURL *curl = NULL;
    struct curl_slist *headers = NULL;
    char *authorization = NULL;
    char error_buffer[CURL_ERROR_SIZE] = {0};
    long status = 0;
    int exit_code = 1;
    size_t authorization_length =
        strlen(token) + sizeof("Authorization: Bearer ");

    if (!is_secure_api_url(url)) {
        fprintf(stderr, "Error: use HTTPS (HTTP is allowed only for localhost).\n");
        return 1;
    }

    authorization = (char *)malloc(authorization_length);
    if (authorization == NULL) {
        fprintf(stderr, "Error: unable to allocate request headers.\n");
        return 1;
    }
    snprintf(authorization, authorization_length,
             "Authorization: Bearer %s", token);
    headers = curl_slist_append(headers, authorization);
    if (headers == NULL) {
        fprintf(stderr, "Error: unable to prepare request headers.\n");
        goto cleanup;
    }
    {
        struct curl_slist *updated_headers =
            curl_slist_append(headers, "Accept: application/json");
        if (updated_headers == NULL) {
            fprintf(stderr, "Error: unable to prepare request headers.\n");
            goto cleanup;
        }
        headers = updated_headers;
    }

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        fprintf(stderr, "Error: could not initialize libcurl.\n");
        goto cleanup;
    }
    curl = curl_easy_init();
    if (curl == NULL) {
        fprintf(stderr, "Error: could not initialize the API request.\n");
        goto cleanup_curl;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_response);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, stdout);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, error_buffer);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS,
                     (long)(CURLPROTO_HTTPS | CURLPROTO_HTTP));

    {
        CURLcode result = curl_easy_perform(curl);
        if (result != CURLE_OK) {
            fprintf(stderr, "Error: API request failed: %s\n",
                    error_buffer[0] == '\0' ? curl_easy_strerror(result) : error_buffer);
            goto cleanup_curl;
        }
    }

    if (curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status) != CURLE_OK) {
        fprintf(stderr, "Error: could not read the API response status.\n");
        goto cleanup_curl;
    }
    fprintf(stderr, "HTTP status: %ld\n", status);
    exit_code = status >= 200 && status < 300 ? 0 : 1;

cleanup_curl:
    if (curl != NULL) {
        curl_easy_cleanup(curl);
    }
    curl_global_cleanup();
cleanup:
    curl_slist_free_all(headers);
    free(authorization);
    return exit_code;
}
#endif

int main(int argc, char **argv)
{
    const char *token = getenv("MDCOMPILER_ACCESS_TOKEN");

    if (argc == 2 &&
        (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        printf("Usage: mdcompiler-auth <API endpoint URL>\n");
        printf("Set MDCOMPILER_ACCESS_TOKEN in the environment before running.\n");
        return 0;
    }
    if (argc != 2) {
        fprintf(stderr, "Usage: mdcompiler-auth <API endpoint URL>\n");
        return 2;
    }
    if (!is_valid_bearer_token(token)) {
        fprintf(stderr, "Error: set MDCOMPILER_ACCESS_TOKEN to a valid Bearer token.\n");
        return 2;
    }

    return request_api(argv[1], token);
}