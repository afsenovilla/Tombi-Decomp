/* The link option's socket (runtime/link.c): a loopback connection to the launcher (tools/port_link.py, LinkBridge.java),
 * which talks to the relay.  Native code in every build: the wasm module imports it (port2/wasm/host.c includes this
 * file).  Never blocks once connected; no close(): that name can be the game's own. */
#if defined(__wasm__)
#elif defined(__3DS__) || defined(__SWITCH__)
int port_link_net_open(int port) { (void)port; return 0; }
int port_link_net_send(const void *p, int n) { (void)p; (void)n; return -1; }
int port_link_net_recv(void *p, int cap) { (void)p; (void)cap; return -1; }
#else
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
typedef int socklen_type;
#define LAST_AGAIN() (WSAGetLastError() == WSAEWOULDBLOCK)
#define NOSIG 0
#else
#include <errno.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define LAST_AGAIN() (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)
#define NOSIG (MSG_NOSIGNAL | MSG_DONTWAIT)      /* (a flag: ioctl is one of the console's own names here) */
#endif

static SOCKET net_sock = INVALID_SOCKET;

int port_link_net_open(int port) {
    struct sockaddr_in a;
    int on = 1;
#ifdef _WIN32
    WSADATA wd;
    u_long nb = 1;
    if (WSAStartup(MAKEWORD(2, 2), &wd)) return 0;
#endif
    net_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (net_sock == INVALID_SOCKET) return 0;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((unsigned short)port);
    a.sin_addr.s_addr = htonl(0x7F000001);
    if (connect(net_sock, (struct sockaddr *)&a, sizeof a)) return 0;
    setsockopt(net_sock, IPPROTO_TCP, TCP_NODELAY, (const char *)&on, sizeof on);
#ifdef _WIN32
    ioctlsocket(net_sock, FIONBIO, &nb);
#endif
    return 1;
}
/* the bytes taken, 0 when the socket's buffer is full, -1 when the connection has ended */
int port_link_net_send(const void *p, int n) {
    int r = (int)send(net_sock, (const char *)p, n, NOSIG);
    return r >= 0 ? r : LAST_AGAIN() ? 0 : -1;
}
/* the bytes read, 0 when there are none yet, -1 when the connection has ended */
int port_link_net_recv(void *p, int cap) {
    int r = (int)recv(net_sock, (char *)p, cap, NOSIG);
    return r > 0 ? r : r < 0 && LAST_AGAIN() ? 0 : -1;
}
#endif
