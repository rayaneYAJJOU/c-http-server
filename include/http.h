#ifndef HTTP_H
#define HTTP_H

#include <stddef.h>

#define HTTP_VERSION "HTTP/1.1"
#define MAX_HEADERS 128

#define GENERIC_RESPONSE_HEADERS 2

#define BODY_INITIAL_CAPACITY 4096
#define HEADERS_INITIAL_CAPACITY 10

typedef enum HttpStatusCode {
    HTTP_CODE_UNKNOWN = 0,
    HTTP_OK = 200,
    HTTP_FOUND = 302,
    HTTP_BAD_REQUEST = 400,
    HTTP_FORBIDDEN = 403,
    HTTP_NOT_FOUND = 404,
    HTTP_METHOD_NOT_ALLOWED = 405,
    HTTP_URI_TOO_LONG = 414,
    HTTP_REQUEST_HEADER_FIELD_TOO_LARGE = 431,
    HTTP_INTERNAL_SERVER_ERROR = 500,
    HTTP_HTTP_VERSION_NOT_SUPPORTED = 505
} HttpStatusCode;

typedef enum HttpRequestMethod {
    HTTP_METHOD_UNKNOWN = 0,
    HTTP_GET,
    HTTP_POST,
    HTTP_PUT,
    HTTP_PATCH,
    HTTP_DELETE,
    HTTP_OPTIONS
} HttpRequestMethod;

typedef enum HttpParseResult {
    HTTP_PARSE_ERROR = -1,
    HTTP_PARSE_INCOMPLETE = 1,
    HTTP_PARSE_SUCCESS = 0
} HttpParseResult;

typedef enum HttpSerializeResult {
    HTTP_SERIALIZE_ERROR = -1,
    HTTP_SERIALIZE_INCOMPLETE = 1,
    HTTP_SERIALIZE_SUCCESS = 0
} HttpSerializeResult;

typedef struct HttpBody {
    unsigned char *data;
    size_t size;
    size_t capacity;
} HttpBody;

typedef struct HttpHeader {
    char *key;
    char *value;
} HttpHeader;

typedef struct HttpHeaders {
    HttpHeader *headers;
    size_t count;
    size_t capacity;
} HttpHeaders;

typedef struct HttpRequest {
    HttpRequestMethod method;
    char *method_string;
    char *target;
    char *version;
    
    HttpHeaders *headers;
    HttpBody *body;
} HttpRequest;

typedef struct HttpResponse {
    HttpStatusCode code;
    char *code_string;

    HttpHeaders *headers;
    HttpBody *body;
} HttpResponse;

HttpBody *http_body_init(const unsigned char *data, size_t data_size);
HttpHeaders *http_headers_init(const HttpHeader *header_arr, size_t headers_count);
HttpRequest *http_request_init(const char *method_string, const char *target, const char *version, HttpHeaders *headers, HttpBody *body);
HttpResponse *http_response_init(const char *code_string, HttpHeaders *headers, HttpBody *body);

int http_body_append(HttpBody *body, const unsigned char *data, size_t data_size);
int http_headers_add(HttpHeaders *headers, const HttpHeader header);

void free_http_body(HttpBody *body);
void free_http_headers(HttpHeaders *headers);
void free_http_request(HttpRequest *request);
void free_http_response(HttpResponse *response);

int parse_status_code(HttpStatusCode code, char *buffer, size_t buffer_size);
int parse_request_method(HttpRequestMethod method, char *buffer, size_t buffer_size);

HttpStatusCode get_status_code(const char *code);
HttpRequestMethod get_request_method(const char *method);

HttpRequest *parse_http_request(const unsigned char *byte_data, size_t data_size, HttpParseResult *result);
HttpSerializeResult serialize_http_response(const HttpResponse *response, unsigned char *byte_buffer, size_t buffer_size);

HttpResponse *response_bad_request(void);
HttpResponse *response_not_found(void);
HttpResponse *response_uri_too_long(void);
HttpResponse *response_internal_server_error(void);

#endif