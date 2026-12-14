/* See LICENSE file for copyright and license details. */
#include "common.h"


struct server *
open_server(uint16_t port)
{
	static struct epoll_event ev;
	struct sockaddr_in addr;
	struct server *srv;

	srv = ecalloc(1u, sizeof(*srv));

	srv->type = SERVER;
	srv->port = port;

	srv->fd = socket(PF_INET, SOCK_STREAM, 0);
	if (srv->fd < 0)
		eprintf("socket PF_INET SOCK_STREAM 0:");

	if (setsockopt(srv->fd, SOL_SOCKET, SO_REUSEADDR, &(int){1}, (socklen_t)sizeof(int)))
		weprintf("setsockopt <tcp/ip socket> SOL_SOCKET SO_REUSEADDR &1:");

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);
	if (bind(srv->fd, (void *)&addr, sizeof(addr)))
		eprintf("bind <tcp/ip socket> {.sin_family=AF_INET .sin_addr.s_addr=INADDR_ANY .sin_port=%u}:", port);

	if (listen(srv->fd, SOMAXCONN))
		eprintf("listen 0.0.0.0::%u SOMAXCONN:", port);

	ev.events = EPOLLIN;
	ev.data.ptr = srv;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, srv->fd, &ev))
		eprintf("epoll_ctl <epoll> EPOLL_CTL_ADD 0.0.0.0::%u {.events=EPOLLIN}:", port);

	return srv;
}


void
close_server(struct server *srv)
{
	file_closed = 1;
	close(srv->fd);
	free(srv);
}


void
read_server(struct server *srv)
{
	int fd;

again:
	fd = accept4(srv->fd, NULL, NULL, SOCK_NONBLOCK);
	if (fd < 0) {
		switch (errno) {
		case EINTR:
			goto again;

		case EAGAIN:
		case ECONNABORTED:
		case EPERM:
		case EPROTO:
			return;

		default:
			eprintf("accept 0.0.0.0:%u NULL NULL:", srv->port);
		}
	}

	DISCARD_RESULT(int, add_client(fd));
}
