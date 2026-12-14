/* See LICENSE file for copyright and license details. */
#include "common.h"

USAGE("[-r host:port] ... [-l port] [device] ...");


char hostname[16];
int epoll_fd;
int file_closed = 0;
struct head clients_head;
struct head clients_tail;
struct head input_devices_head;
struct head input_devices_tail;

static struct server *server;


void
kvmd_usage(void)
{
	usage();
}


void
cycle_client(struct input_device *triggered_by)
{
	struct client *clt = triggered_by->client;
	struct head *iterator;
	struct input_device *dev;

	do {
		if (clt) {
			if (HAS_NEXT(clt)) {
				clt = NEXT_CLIENT(clt);
			} else {
				clt = NULL;
			}
		} else if (HAS_NEXT(&clients_head)) {
			clt = NEXT_CLIENT(&clients_head);
		} else {
			return;
		}
	} while (clt && (clt->input_state.status < ACTIVE || clt->output_state.status < ACTIVE));

	for (EACH_INPUT_DEVICE(&dev, &iterator)) {
		if (dev->dead)
			continue;
		/* TODO generate SYN_REPORT on current client if not seen */
		DISCARD_RESULT(int, send_active_input_device_inputs(dev, 1)); /* TODO handle -1 return */
		dev->client = clt;
		DISCARD_RESULT(int, sync_input_device_output(dev)); /* TODO handle -1 return */
		DISCARD_RESULT(int, send_active_input_device_inputs(dev, 0)); /* TODO handle -1 return */
	}
}


int
main(int argc, char *argv[])
{
	char **remotes = NULL;
	size_t nremotes = 0u;
	struct epoll_event evs[16];
	uint16_t port = 0u;
	size_t i, n;
	int r, fd;

	ARGBEGIN {
	case 'c':
		remotes = ereallocarray(remotes, nremotes + 1u, sizeof(*remotes));
		remotes[nremotes++] = ARG();
		break;
	case 'l':
		if (port || parse_port(&port, ARG()))
			usage();
		break;
	default:
		usage();
	} ARGEND;

	fd = open("/dev/null", O_RDWR);
	if (fd < 0)
		eprintf("/dev/null O_RDWR:");
	while (fd < STDERR_FILENO) {
		fd = dup(fd);
		if (fd < 0)
			exit(1);
	}
	if (fd > STDERR_FILENO)
		close(fd);

	INIT_LIST(&clients);
	INIT_LIST(&input_devices);

	gethostname(hostname, sizeof(hostname));
	hostname[sizeof(hostname) - 1u] = '\0';
	n = strlen(hostname);
	memset(&hostname[n], 0, sizeof(hostname) - n);
	clean_text(hostname);

	epoll_fd = epoll_create1(0);
	if (epoll_fd < 0)
		eprintf("epoll_create1 0:");

	server = port ? open_server(port) : NULL;

	for (; argc--; argv++)
		if (open_input_device(*argv))
			exit(1);

	for (i = 0u; i < nremotes; i++)
		if (open_client(remotes[i]))
			exit(1);
	free(remotes);
	remotes = NULL;
	nremotes = 0u;

	for (;;) {
		r = epoll_wait(epoll_fd, evs, ELEMSOF(evs), -1);
		if (r < 0) {
			if (errno == EINTR)
				continue;
			eprintf("epoll_wait <epoll> <buffer> %zu -1:", ELEMSOF(evs));
		}
		n = (size_t)r;

		for (i = 0u; i < n; i++) {
			switch (*REINTERPRET(enum file_type *, evs[i].data.ptr)) {
			case CLIENT:
				if (evs[i].events & EPOLLOUT) {
					if (write_client(evs[i].data.ptr))
						goto client_fail;
					evs[i].events ^= EPOLLOUT;
				}
				if (evs[i].events)
					if (read_client(evs[i].data.ptr))
						goto client_fail;
				break;
			client_fail:
				close_client(evs[i].data.ptr);
				break;
			case INPUT_DEVICE:
				if (read_input_device(evs[i].data.ptr))
					close_input_device(evs[i].data.ptr);
				break;
			case OUTPUT_DEVICE:
				if (read_output_device(evs[i].data.ptr))
					close_output_device(evs[i].data.ptr);
				break;
			case SERVER:
				read_server(evs[i].data.ptr);
				break;
			default:
				ABORT();
			}

			if (file_closed) {
				file_closed = 0;
				break;
			}
		}
	}

	if (server)
		close_server(server);
	while (HAS_NEXT(&clients_head))
		close_client(NEXT_CLIENT(&clients_head));
	while (HAS_NEXT(&input_devices_head))
		close_input_device(NEXT_INPUT_DEVICE(&input_devices_head));

	return 0;
}
