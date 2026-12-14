/* See LICENSE file for copyright and license details. */
#include "common.h"


WUR static int
device_removed(struct client *clt, const unsigned char *msg, size_t msglen)
{
	struct serial_number sn;
	struct head *iterator;
	struct output_device *dev;

	if (parse_serial_number(&sn, &msg, &msglen) || msglen)
		return -1;

	for (EACH_OUTPUT_DEVICE_IN(&dev, clt, &iterator))
		if (dev->serial_number.low == sn.low && dev->serial_number.high == sn.high)
			close_output_device(dev);

	return 0;
}


WUR static int
input_event_received(struct client *clt, const unsigned char *msg, size_t msglen)
{
	static struct input_event ev;
	uint32_t u32[4];
	uint16_t u16[2];
	uint64_t high, low;
	struct head *iterator;
	struct output_device *odev;
	struct input_device *idev;
	int first;

	if (msglen != BUFFER_SIZE_INPUT_EVENT)
		return -1;

	memcpy(u32, msg, 4u * sizeof(*u32));
	msg = &msg[4u * sizeof(*u32)];
	u32[0] = ntohl(u32[0]);
	u32[1] = ntohl(u32[1]);
	u32[2] = ntohl(u32[2]);
	u32[3] = ntohl(u32[3]);
	high = ((uint64_t)u32[0] << 32) | (uint64_t)u32[1];
	low = ((uint64_t)u32[2] << 32) | (uint64_t)u32[3];

	memcpy(u16, msg, 2u * sizeof(*u16));
	msg = &msg[2u * sizeof(*u16)];
	ev.type = ntohs(u16[0]);
	ev.code = ntohs(u16[1]);

	memcpy(u32, msg, 1u * sizeof(*u32));
	msg = &msg[1u * sizeof(*u32)];
	u32[0] = ntohl(u32[0]);
	ev.value = (int32_t)u32[0];

	for (first = 1, EACH_OUTPUT_DEVICE_IN(&odev, clt, &iterator), first = 0) {
		if (odev->serial_number.low == low && odev->serial_number.high == high) {
			if (output_event(odev, &ev)) {
				close_output_device(odev);
			} else if (!first) {
				UNLINK(odev);
				ADD_AFTER(odev, &clt->output_devices_head);
			}
			break;
		}
	}

	for (EACH_INPUT_DEVICE(&idev, &iterator)) {
		if (idev->serial_number.low == low && idev->serial_number.high == high) {
			if (!idev->dead && idev->client != clt)
				break;
			return input_event(idev, &ev);
		}
	}

	return 0;
}


WUR static int
parse_led_state_request(struct serial_number *serial_number_out, const unsigned char *msg, size_t msglen)
{
	if (parse_serial_number(serial_number_out, &msg, &msglen) || msglen)
		return -1;
	return 0;
}


WUR static int
send_led_state(struct client *clt, const struct output_device *dev)
{
	struct input_event ev = {.type = EV_LED};
	size_t i, j, code;
	int any = 0;

	for (i = 0u; i < dev->ev_led_end; i++) {
		if (!dev->ev_led_have[i])
			continue;
		for (j = 0u; j < BITSOF(*dev->ev_led_have); j++) {
			if (!((dev->ev_led_have[i] >> j) & 1u))
				continue;
			code = i * BITSOF(*dev->ev_led_have) + j;
			ev.code = (uint16_t)code;
			ev.value = (int32_t)((dev->ev_led_active[i] >> j) & 1u);
			if (send_input_event(clt, &dev->serial_number, &ev, 1, 1))
				return -1;
			any = 1;
		}
	}

	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (send_input_event(clt, &dev->serial_number, &ev, 0, 0))
			return -1;
	}

	return 0;
}


WUR static int
led_state_requested(struct client *clt, const struct serial_number *serial_number)
{
	struct head *iterator;
	struct output_device *dev;

	for (EACH_OUTPUT_DEVICE_IN(&dev, clt, &iterator))
		if (dev->serial_number.low == serial_number->low &&
		    dev->serial_number.high == serial_number->high)
			return send_led_state(clt, dev);

	return 0;
}


int
add_client(int fd)
{
	static struct epoll_event ev;
	struct client *clt;

	if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &(int){1}, (socklen_t)sizeof(int))) {
		weprintf("setsockopt <client> IPPROTO_TCP TCP_NODELAY &1:");
		return -1;
	}
	if (setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &(int){1}, (socklen_t)sizeof(int))) {
		weprintf("setsockopt <client> SOL_SOCKET SO_KEEPALIVE &1:");
		return -1;
	}

	clt = ecalloc(1u, sizeof(*clt));

	clt->type = CLIENT;
	clt->fd = fd;
	clt->prev = NULL;
	clt->next = NULL;
	clt->output_polling = 1;

	INIT_LIST(&clt->output_devices);

	clt->messages_head = NULL;
	clt->messages_tail = NULL;

	ev.events = EPOLLIN | EPOLLOUT;
	ev.data.ptr = clt;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, clt->fd, &ev)) {
		weprintf("epoll_ctl <epoll> EPOLL_CTL_ADD <client> {.events=EPOLLIN|EPOLLOUT}:");
		close(clt->fd);
		free(clt);
		return -1;
	}

	ADD_BEFORE(clt, &clients_tail);

	return 0;
}


int
open_client(char *address)
{
	struct addrinfo hints = {
		.ai_family = PF_INET,
		.ai_socktype = SOCK_STREAM,
	};
	struct addrinfo *info;
	char *port;
	int fd, error, flags;

	port = strchr(address, ':');
	if (!port)
		kvmd_usage();
	*port++ = '\0';

	error = getaddrinfo(address, port, &hints, &info);
	if (error) {
		weprintf("getaddrinfo %s %s {.ai_family=PF_INET .ai_socktype=SOCK_STREAM}: %s\n",
		         address, port, gai_strerror(error));
		return -1;
	}

	fd = socket(info->ai_family, info->ai_socktype, info->ai_protocol);
	if (fd < 0) {
		weprintf("socket PF_INET SOCK_STREAM 0:");
		return -1;
	}
	if (connect(fd, info->ai_addr, info->ai_addrlen)) {
		weprintf("connect %s:", address);
		return -1;
	}
	freeaddrinfo(info);

	flags = fcntl(fd, F_GETFL);
	if (flags < 0) {
		weprintf("fcntl <client> F_GETFL:");
		return -1;
	}
	flags |= O_NONBLOCK;
	if (fcntl(fd, F_SETFL, flags) < 0) {
		weprintf("fcntl <client> F_SETFL <current flags>|O_NONBLOCK:");
		return -1;
	}

	return add_client(fd);
}


int
write_client(struct client *clt)
{
	static struct epoll_event ev;
	struct message *message;
	struct head *next;
	uint16_t u16;
	ssize_t r;

again:
	switch (clt->output_state.status) {
	case HOSTNAME:
		r = send(clt->fd, &hostname[clt->output_state.s.hostname.sent],
		         sizeof(hostname) - clt->output_state.s.hostname.sent, MSG_NOSIGNAL);
		if (r < 0)
			goto failure;
		clt->output_state.s.hostname.sent += (uint8_t)(size_t)r;
		if (clt->output_state.s.hostname.sent < (uint8_t)sizeof(hostname))
			goto again;
		clt->output_state.status = ACTIVE;
		clt->output_state.s.active.new_input_device = NULL;
		if (HAS_NEXT(&input_devices_head)) {
			clt->output_state.s.active.new_input_device = NEXT_INPUT_DEVICE(&input_devices_head);
			clt->output_state.s.active.new_input_device->refcount += 1u;
		}
		/* fall through */

	case ACTIVE:
		if (clt->output_state.s.active.new_input_device) {
		next_input_device:
			if (clt->output_state.s.active.new_input_device->dead) {
				next = NEXT_HEAD(clt->output_state.s.active.new_input_device);
				goto dead_input_device;
			}
			clt->output_state.s.active.size = format_input_device(&clt->output_state.s.active.buffer[3u],
			                                                      clt->output_state.s.active.new_input_device);
			u16 = htons(clt->output_state.s.active.size);
			memcpy(&clt->output_state.s.active.buffer[0], &u16, 2u);
			clt->output_state.s.active.buffer[2u] = (unsigned char)NEW_DEVICE;
			clt->output_state.s.active.size += 3u;
			clt->output_state.s.active.sent = 0u;
			clt->output_state.status = ACTIVE_NEW_DEVICE;
			/* fall through */
	case ACTIVE_NEW_DEVICE:
			r = send(clt->fd, &clt->output_state.s.active.buffer[clt->output_state.s.active.sent],
				 clt->output_state.s.active.size - clt->output_state.s.active.sent, MSG_NOSIGNAL);
			if (r < 0)
				goto failure;
			clt->output_state.s.active.sent += (uint16_t)(size_t)r;
			if (clt->output_state.s.active.sent < clt->output_state.s.active.size)
				goto again;
			clt->output_state.s.active.new_input_device->refcount -= 1u;
			next = NEXT_HEAD(clt->output_state.s.active.new_input_device);
		dead_input_device:
			if (next->next) {
				clt->output_state.s.active.new_input_device = REINTERPRET(struct input_device *, next);
				clt->output_state.s.active.new_input_device->refcount += 1u;
				goto next_input_device;
			} else {
				clt->output_state.s.active.new_input_device = NULL;
				clt->output_state.status = ACTIVE;
				goto again;
			}
		}
		if (clt->messages_head) {
			message = clt->messages_head;
			r = send(clt->fd, &message->data[message->sent], message->length - message->sent, MSG_NOSIGNAL);
			if (r < 0)
				goto failure;
			message->sent += (size_t)r;
			if (message->sent < message->length)
				return 0;
			clt->messages_head = message->next;
			if (!clt->messages_head)
				clt->messages_tail = NULL;
			free(message);
			goto again;
		}
		break;

	default:
		ABORT();
	}

	if (clt->output_polling) {
		clt->output_polling = 0;
		ev.events = EPOLLIN;
		ev.data.ptr = clt;
		if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, clt->fd, &ev)) {
			weprintf("epoll_ctl <epoll> EPOLL_CTL_MOD <client> {.events=EPOLLIN}:");
			return -1;
		}
	}

	return 0;

failure:
	if (errno == EINTR)
		goto again;
	if (errno == EAGAIN)
		return 0;
	weprintf("send %s:", clt->hostname);
	return -1;
}


int
read_client(struct client *clt)
{
	struct input_device_info devinfo;
	struct serial_number serial_number;
	uint16_t msglen;
	ssize_t r;

again:
	switch (clt->input_state.status) {
	case HOSTNAME:
		r = recv(clt->fd, &clt->hostname[clt->input_state.s.hostname.received],
		         sizeof(clt->hostname) - clt->input_state.s.hostname.received, 0);
		if (r <= 0)
			goto failure;
		clt->input_state.s.hostname.received += (uint8_t)(size_t)r;
		if (clt->input_state.s.hostname.received < (uint8_t)sizeof(clt->hostname))
			return 0;
		clt->hostname[sizeof(clt->hostname) - 1u] = '\0';
		if (!is_text_clean(clt->hostname))
			goto protocol_error;
		clt->input_state.status = ACTIVE;
		/* fall through */

	case ACTIVE:
		r = recv(clt->fd, &clt->input_state.s.active.buffer[clt->input_state.s.active.received],
		         sizeof(clt->input_state.s.active.buffer) - clt->input_state.s.active.received, 0);
		if (r <= 0)
			goto failure;
		clt->input_state.s.active.received += (uint8_t)(size_t)r;
	active_buffered:
		if (clt->input_state.s.active.received < 2u)
			return 0;
		memcpy(&msglen, clt->input_state.s.active.buffer, 2u);
		msglen = ntohs(msglen);
		if (msglen > sizeof(clt->input_state.s.active.buffer) - 3u)
			goto protocol_error;
		if (clt->input_state.s.active.received < msglen + 3u)
			return 0;
		switch ((enum event)clt->input_state.s.active.buffer[2u]) {
		case NEW_DEVICE:
			if (parse_input_device(&devinfo, &clt->input_state.s.active.buffer[3u], (size_t)msglen))
				goto protocol_error;
			if (new_output_device(clt, &devinfo))
				return -1;
			break;
		case REMOVED_DEVICE:
			if (device_removed(clt, &clt->input_state.s.active.buffer[3u], (size_t)msglen))
				goto protocol_error;
			break;
		case INPUT_EVENT:
			if (input_event_received(clt, &clt->input_state.s.active.buffer[3u], (size_t)msglen))
				goto protocol_error;
			break;
		case LED_STATE_REQUEST:
			if (parse_led_state_request(&serial_number, &clt->input_state.s.active.buffer[3u], (size_t)msglen))
				goto protocol_error;
			if (led_state_requested(clt, &serial_number))
				return -1;
			break;
		default:
			goto protocol_error;
		}
		msglen += 3u;
		memmove(&clt->input_state.s.active.buffer[0], &clt->input_state.s.active.buffer[msglen],
		        clt->input_state.s.active.received -= (uint16_t)msglen);
		goto active_buffered;

	default:
	case ACTIVE_NEW_DEVICE:
		ABORT();
	}

	return 0;

failure:
	if (!r)
		return -1;
	if (errno == EINTR)
		goto again;
	if (errno == EAGAIN)
		return 0;
	weprintf("recv %s:", clt->hostname);
	return -1;

protocol_error:
	weprintf("protocol error from %s", clt->hostname);
	return -1;
}


void
close_client(struct client *clt)
{
	struct head *iterator;
	struct input_device *input_device;
	struct message *message;

	UNLINK(clt);

	close(clt->fd);
	file_closed = 1;

	while (clt->messages_head) {
		message = clt->messages_head;
		clt->messages_head = message->next;
		free(message);
	}

	while (HAS_NEXT(&clt->output_devices_head))
		close_output_device(NEXT_OUTPUT_DEVICE(&clt->output_devices_head));

	for (EACH_INPUT_DEVICE(&input_device, &iterator)) {
		if (input_device->dead || input_device->client != clt)
			continue;
		input_device->client = NULL;
		if (sync_input_device(input_device)) {
			iterator = PREV_HEAD(iterator);
			close_input_device(input_device);
		}
	}

	free(clt);
}


int
allocate_message(unsigned char **msg_out, struct client *clt, size_t msglen)
{
	struct message *msg = emalloc(sizeof(*msg) + msglen);
	msg->next = NULL;
	msg->length = msglen;
	msg->sent = 0u;
	if (clt->messages_tail)
		clt->messages_tail->next = msg;
	else
		clt->messages_head = msg;
	clt->messages_tail = msg;
	*msg_out = msg->data;
	return 0;
}


int
send_message(struct client *clt, int have_more, int expect_more)
{
	static struct epoll_event ev;

	(void) have_more;
	(void) expect_more;

	/* TODO write immedately if not already polling */

	if (!clt->output_polling) {
		clt->output_polling = 1;
		ev.events = EPOLLIN | EPOLLOUT;
		ev.data.ptr = clt;
		if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, clt->fd, &ev)) {
			weprintf("epoll_ctl <epoll> EPOLL_CTL_MOD <client> {.events=EPOLLIN|EPOLLOUT}:");
			return -1;
		}
	}

	return 0;
}
