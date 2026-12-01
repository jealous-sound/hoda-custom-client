#include "../source/platform.h"

#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define TEST_REQUEST_CAP 4096
#define TEST_URL_CAP 128
#define TEST_PATH_CAP 1024
#define TEST_HEADER_CAP 128
#define TEST_BACKLOG 8
#define TEST_TIMEOUT_SECONDS 5
#define TEST_HTTP_OK 200
#define TEST_HTTP_PARTIAL_CONTENT 206
#define TEST_HTTP_NOT_FOUND 404
#define TEST_HTTP_UNAVAILABLE 503
#define TEST_HEAD_END "\r\n\r\n"
#define TEST_LENGTH_HEADER "Content-Length: "
#define TEST_RANGE_HEADER "Range: bytes="
#define TEST_REVISION_HEADER "X-Test-Revision"
#define TEST_REVISION "7"
#define TEST_PACK "0123456789abcdefghijklmnopqrstuvwxyz"
#define TEST_PACK_BYTES_ALREADY_ON_DISK 10
#define TEST_OVERLAPPING_REQUESTS 2
#define TEST_UNREACHABLE_SERVER "http://127.0.0.1:1/echo"
#define TEST_LOCAL_ADDRESS "127.0.0.1"
#define TEST_PROXY_BYPASS_ENV "no_proxy"
#define TEST_TEMPORARY_TEMPLATE "hod_platform_http_XXXXXX"
#define TEST_PROGRAM_THAT_EXITS_AT_ONCE "/usr/bin/true"

typedef struct {
    int listener;
    int port;
    pthread_mutex_t lock;
    pthread_cond_t arrived;
    int accepted;
    int waiting_together;
} TestServer;

typedef struct {
    char text[TEST_REQUEST_CAP];
    size_t length;
    const char *body;
} TestRequest;

static TestServer test_server = {.lock = PTHREAD_MUTEX_INITIALIZER, .arrived = PTHREAD_COND_INITIALIZER};
static char test_directory[TEST_PATH_CAP];

static bool TestReadRequest(int client, TestRequest *request) {
    request->length = 0;
    request->text[0] = '\0';
    for (;;) {
        char *head_end = strstr(request->text, TEST_HEAD_END);
        if (head_end) {
            const char *declared = strstr(request->text, TEST_LENGTH_HEADER);
            size_t body_bytes =
                declared && declared < head_end ? strtoul(declared + strlen(TEST_LENGTH_HEADER), NULL, 10) : 0;
            request->body = head_end + strlen(TEST_HEAD_END);
            if (request->text + request->length >= request->body + body_bytes) return true;
        }
        size_t room = sizeof(request->text) - 1 - request->length;
        ssize_t received = room > 0 ? recv(client, request->text + request->length, room, 0) : 0;
        if (received <= 0) return false;
        request->length += (size_t)received;
        request->text[request->length] = '\0';
    }
}

static bool TestReply(int client, int status, const char *extra_header, const char *body) {
    char reply[TEST_REQUEST_CAP];
    int length = snprintf(
        reply,
        sizeof(reply),
        "HTTP/1.1 %d Test\r\n" TEST_LENGTH_HEADER "%zu\r\n" TEST_REVISION_HEADER ": " TEST_REVISION "\r\n%s\r\n%s",
        status,
        strlen(body),
        extra_header,
        body
    );
    return send(client, reply, (size_t)length, 0) == length;
}

static bool TestRequestIs(const TestRequest *request, const char *method_and_path) {
    size_t length = strlen(method_and_path);
    return strncmp(request->text, method_and_path, length) == 0 && request->text[length] == ' ';
}

static bool TestWaitForOverlappingRequests(void) {
    struct timespec deadline = {.tv_sec = time(NULL) + TEST_TIMEOUT_SECONDS};
    pthread_mutex_lock(&test_server.lock);
    test_server.waiting_together++;
    pthread_cond_broadcast(&test_server.arrived);
    while (test_server.waiting_together < TEST_OVERLAPPING_REQUESTS &&
           pthread_cond_timedwait(&test_server.arrived, &test_server.lock, &deadline) != ETIMEDOUT) {}
    bool overlapped = test_server.waiting_together >= TEST_OVERLAPPING_REQUESTS;
    pthread_mutex_unlock(&test_server.lock);
    return overlapped;
}

static bool TestReplyPack(int client, const TestRequest *request) {
    const char *range = strstr(request->text, TEST_RANGE_HEADER);
    if (!range) return TestReply(client, TEST_HTTP_OK, "", TEST_PACK);
    size_t total = strlen(TEST_PACK);
    size_t offset = strtoul(range + strlen(TEST_RANGE_HEADER), NULL, 10);
    char content_range[TEST_HEADER_CAP];
    snprintf(content_range, sizeof(content_range), "Content-Range: bytes %zu-%zu/%zu\r\n", offset, total - 1, total);
    return TestReply(client, TEST_HTTP_PARTIAL_CONTENT, content_range, &TEST_PACK[offset]);
}

static bool TestAnswerAndStayConnected(int client, const TestRequest *request) {
    if (TestRequestIs(request, "POST /echo")) return TestReply(client, TEST_HTTP_OK, "", request->body);
    if (TestRequestIs(request, "GET /pack")) return TestReplyPack(client, request);
    if (TestRequestIs(request, "GET /together")) {
        int status = TestWaitForOverlappingRequests() ? TEST_HTTP_OK : TEST_HTTP_UNAVAILABLE;
        return TestReply(client, status, "", "together");
    }
    if (TestRequestIs(request, "GET /hang-up")) {
        TestReply(client, TEST_HTTP_OK, "", "bye");
        return false;
    }
    return TestReply(client, TEST_HTTP_NOT_FOUND, "", "");
}

static void *TestServeConnection(void *argument) {
    int client = (int)(intptr_t)argument;
    TestRequest request;
    while (TestReadRequest(client, &request) && TestAnswerAndStayConnected(client, &request)) {}
    close(client);
    return NULL;
}

static void *TestAcceptConnections(void *argument) {
    (void)argument;
    for (;;) {
        int client = accept(test_server.listener, NULL, NULL);
        if (client < 0) return NULL;
        pthread_mutex_lock(&test_server.lock);
        test_server.accepted++;
        pthread_mutex_unlock(&test_server.lock);
        pthread_t connection;
        if (pthread_create(&connection, NULL, TestServeConnection, (void *)(intptr_t)client) == 0)
            pthread_detach(connection);
        else
            close(client);
    }
}

static void TestStartServer(void) {
    struct sockaddr_in address = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    socklen_t address_size = sizeof(address);
    test_server.listener = socket(AF_INET, SOCK_STREAM, 0);
    assert(test_server.listener >= 0);
    assert(bind(test_server.listener, (struct sockaddr *)&address, sizeof(address)) == 0);
    assert(listen(test_server.listener, TEST_BACKLOG) == 0);
    assert(getsockname(test_server.listener, (struct sockaddr *)&address, &address_size) == 0);
    test_server.port = ntohs(address.sin_port);
    pthread_t acceptor;
    assert(pthread_create(&acceptor, NULL, TestAcceptConnections, NULL) == 0);
    pthread_detach(acceptor);
}

static int TestConnectionsAccepted(void) {
    pthread_mutex_lock(&test_server.lock);
    int accepted = test_server.accepted;
    pthread_mutex_unlock(&test_server.lock);
    return accepted;
}

static void TestServerUrl(const char *path, char *url, size_t capacity) {
    assert((size_t)snprintf(url, capacity, "http://" TEST_LOCAL_ADDRESS ":%d%s", test_server.port, path) < capacity);
}

static bool TestAsk(const char *method, const char *url, const char *body, PlatformHttpResponse *reply) {
    const char *headers[] = {"Content-Type: application/json"};
    PlatformHttpRequest request = {
        .method = method,
        .url = url,
        .headers = headers,
        .header_count = 1,
        .body = body,
        .timeout_seconds = TEST_TIMEOUT_SECONDS,
        .reply_header = TEST_REVISION_HEADER,
    };
    return PlatformHttpSend(&request, reply);
}

static void TestExpectEcho(const char *body) {
    char url[TEST_URL_CAP];
    TestServerUrl("/echo", url, sizeof(url));
    PlatformHttpResponse reply;
    assert(TestAsk("POST", url, body, &reply));
    assert(reply.status == TEST_HTTP_OK);
    assert(strcmp(reply.body, body) == 0);
    assert(strcmp(reply.reply_header_value, TEST_REVISION) == 0);
    free(reply.body);
}

static void TestConsecutiveRequestsShareOneConnection(void) {
    TestExpectEcho("{\"first\":1}");
    int connections = TestConnectionsAccepted();
    TestExpectEcho("{\"second\":2}");
    TestExpectEcho("");
    TestExpectEcho("{\"fourth\":4}");
    assert(TestConnectionsAccepted() == connections);
}

static void TestARequestAfterTheServerHungUpOpensANewConnection(void) {
    char url[TEST_URL_CAP];
    TestServerUrl("/hang-up", url, sizeof(url));
    PlatformHttpResponse reply;
    assert(TestAsk("GET", url, NULL, &reply));
    assert(reply.status == TEST_HTTP_OK);
    free(reply.body);
    int connections = TestConnectionsAccepted();
    TestExpectEcho("{\"after\":\"hang-up\"}");
    assert(TestConnectionsAccepted() == connections + 1);
}

static void *TestAskTogether(void *argument) {
    char url[TEST_URL_CAP];
    TestServerUrl("/together", url, sizeof(url));
    TestAsk("GET", url, NULL, argument);
    return NULL;
}

static void TestOverlappingRequestsAreBothAnswered(void) {
    TestExpectEcho("{\"kept\":true}");
    int connections = TestConnectionsAccepted();
    pthread_t askers[TEST_OVERLAPPING_REQUESTS];
    PlatformHttpResponse replies[TEST_OVERLAPPING_REQUESTS];
    for (int i = 0; i < TEST_OVERLAPPING_REQUESTS; i++)
        assert(pthread_create(&askers[i], NULL, TestAskTogether, &replies[i]) == 0);
    for (int i = 0; i < TEST_OVERLAPPING_REQUESTS; i++) {
        pthread_join(askers[i], NULL);
        assert(replies[i].body && replies[i].status == TEST_HTTP_OK);
        free(replies[i].body);
    }
    assert(TestConnectionsAccepted() == connections + TEST_OVERLAPPING_REQUESTS - 1);
    TestExpectEcho("{\"after\":\"overlap\"}");
    assert(TestConnectionsAccepted() == connections + TEST_OVERLAPPING_REQUESTS - 1);
}

static void TestAFailedRequestLeavesTheNextOneWorking(void) {
    PlatformHttpResponse reply;
    assert(!TestAsk("POST", TEST_UNREACHABLE_SERVER, "{}", &reply));
    assert(reply.body == NULL);
    TestExpectEcho("{\"after\":\"failure\"}");
}

static void TestAStartedProgramDoesNotInheritTheKeptConnection(void) {
    TestExpectEcho("{\"kept\":true}");
    int connections = TestConnectionsAccepted();
    assert(PlatformStartProgram(TEST_PROGRAM_THAT_EXITS_AT_ONCE));
    TestExpectEcho("{\"after\":\"start\"}");
    assert(TestConnectionsAccepted() == connections + 1);
}

static void TestLocalPath(const char *name, char *path, size_t capacity) {
    assert((size_t)snprintf(path, capacity, "%s/%s", test_directory, name) < capacity);
}

static void TestExpectWholePack(const char *path) {
    char stored[sizeof(TEST_PACK) + 1] = "";
    FILE *file = fopen(path, "rb");
    assert(file);
    size_t length = fread(stored, 1, sizeof(stored) - 1, file);
    fclose(file);
    assert(length == strlen(TEST_PACK));
    assert(strcmp(stored, TEST_PACK) == 0);
    remove(path);
}

static void TestDownloadWholePack(const char *name, bool resume) {
    char url[TEST_URL_CAP], path[TEST_PATH_CAP];
    TestServerUrl("/pack", url, sizeof(url));
    TestLocalPath(name, path, sizeof(path));
    assert(PlatformDownload(url, path, resume, NULL, NULL) == PLATFORM_DOWNLOAD_OK);
    TestExpectWholePack(path);
}

static void TestConsecutiveDownloadsShareOneConnection(void) {
    TestDownloadWholePack("first.pack", false);
    int connections = TestConnectionsAccepted();
    TestDownloadWholePack("second.pack", false);
    TestDownloadWholePack("third.pack", false);
    assert(TestConnectionsAccepted() == connections);
}

static void TestAResumedDownloadLeavesTheNextOneWhole(void) {
    char path[TEST_PATH_CAP];
    TestLocalPath("resumed.pack", path, sizeof(path));
    FILE *partial = fopen(path, "wb");
    assert(partial);
    assert(fwrite(TEST_PACK, 1, TEST_PACK_BYTES_ALREADY_ON_DISK, partial) == TEST_PACK_BYTES_ALREADY_ON_DISK);
    fclose(partial);
    TestDownloadWholePack("resumed.pack", true);
    TestDownloadWholePack("whole.pack", false);
}

static void TestAMissingPackFailsAndLeavesTheNextDownloadWorking(void) {
    char url[TEST_URL_CAP], path[TEST_PATH_CAP];
    TestServerUrl("/absent", url, sizeof(url));
    TestLocalPath("absent.pack", path, sizeof(path));
    assert(PlatformDownload(url, path, false, NULL, NULL) == PLATFORM_DOWNLOAD_SERVER_ERROR);
    remove(path);
    TestDownloadWholePack("present.pack", false);
}

static void TestAWriteToAClosedConnectionCannotStopTheProcess(void) {
    struct sigaction broken_pipe;
    assert(sigaction(SIGPIPE, NULL, &broken_pipe) == 0);
    assert(broken_pipe.sa_handler == SIG_IGN);
}

int main(void) {
    setenv(TEST_PROXY_BYPASS_ENV, TEST_LOCAL_ADDRESS, 1);
    const char *temporary = getenv("TMPDIR");
    snprintf(
        test_directory,
        sizeof(test_directory),
        "%s/%s",
        temporary && temporary[0] ? temporary : "/tmp",
        TEST_TEMPORARY_TEMPLATE
    );
    assert(mkdtemp(test_directory));
    TestStartServer();

    TestConsecutiveRequestsShareOneConnection();
    TestARequestAfterTheServerHungUpOpensANewConnection();
    TestOverlappingRequestsAreBothAnswered();
    TestAFailedRequestLeavesTheNextOneWorking();
    TestAStartedProgramDoesNotInheritTheKeptConnection();
    TestConsecutiveDownloadsShareOneConnection();
    TestAResumedDownloadLeavesTheNextOneWhole();
    TestAMissingPackFailsAndLeavesTheNextDownloadWorking();
    TestAWriteToAClosedConnectionCannotStopTheProcess();

    rmdir(test_directory);
    printf("platform http tests passed\n");
    return 0;
}
