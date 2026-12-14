/* See LICENSE file for copyright and license details. */
#include "common.h"


WUR static int
is_switch_trigger(struct input_device *dev, uint16_t keycode)
{
	switch (keycode) {
	case 29u: /* hyper */
	case 125u: /* super */
	case 56u: /* meta */
	case 57u: /* space */
		return IS_IN_RANGE(125u, dev->ev_key) &&
		       IS_SET(29u,  dev->ev_key_active) +
		       IS_SET(125u, dev->ev_key_active) +
		       IS_SET(56u,  dev->ev_key_active) +
		       IS_SET(57u,  dev->ev_key_active) >= 3;
	default:
		return 0;
	}
}


WUR static int
send_event(struct input_device *dev, const struct input_event *ev, int have_more, int expect_more)
{
	if (dev->client)
		return send_input_event(dev->client, &dev->serial_number, ev, have_more, expect_more) ? 0 : 1;
	else if (dev->local_output)
		return output_event(dev->local_output, ev) ? -1 : 1;
	else
		return 1;
}


WUR static int
sync_keys(struct input_device *dev, struct input_event *ev_template)
{
	unsigned long int new_active[sizeof(dev->ev_key_active) / sizeof(unsigned long int)];
	uint8_t i, j;
	int r;

again:
	r = ioctl(dev->fd, EVIOCGKEY(sizeof(new_active)), new_active);
	if (r < 0) {
		if (errno == EINTR)
			goto again;
		weprintf("ioctl %s EVIOCGKEY:", dev->path);
		return -1;
	}

	memset(&((unsigned char *)new_active)[r], 0, sizeof(new_active) - (size_t)r);

	ev_template->type = EV_KEY;

	for (i = 0u; i < dev->ev_key_end; i++) {
		if (dev->ev_key_active[i] == new_active[i])
			continue;
		for (j = 0u; j < BITSOF(*new_active); j++) {
			if (!(((dev->ev_key_active[i] ^ new_active[i]) >> j) & 1u))
				continue;
			ev_template->code = (uint16_t)(i * BITSOF(*new_active) + j);
			ev_template->value = (int32_t)((new_active[i] >> j) & 1u);
			if (send_event(dev, ev_template, 1, 1) < 1)
				return -1;
		}
		dev->ev_key_active[i] = new_active[i];
	}
	return 0;
}


WUR static int
sync_leds(struct input_device *dev, struct input_event *ev_template)
{
	unsigned long int new_active[sizeof(dev->ev_led_active) / sizeof(unsigned long int)];
	uint8_t i, j;
	int r;

again:
	r = ioctl(dev->fd, EVIOCGLED(sizeof(new_active)), new_active);
	if (r < 0) {
		if (errno == EINTR)
			goto again;
		weprintf("ioctl %s EVIOCGLED:", dev->path);
		return -1;
	}

	memset(&((unsigned char *)new_active)[r], 0, sizeof(new_active) - (size_t)r);

	ev_template->type = EV_LED;

	for (i = 0u; i < dev->ev_led_end; i++) {
		if (dev->ev_led_active[i] == new_active[i])
			continue;
		for (j = 0u; j < BITSOF(*new_active); j++) {
			if (!(((dev->ev_led_active[i] ^ new_active[i]) >> j) & 1u))
				continue;
			ev_template->code = (uint16_t)(i * BITSOF(*new_active) + j);
			ev_template->value = (int32_t)((new_active[i] >> j) & 1u);
			if (send_event(dev, ev_template, 1, 1))
				return -1;
		}
		dev->ev_led_active[i] = new_active[i];
	}
	return 0;
}


WUR static uint8_t
get_map_end(const unsigned long int *map, size_t n)
{
	while (n)
		if (map[--n])
			return (uint8_t)(n + 1u);
	return 0u;
}


int
open_input_device(const char *path)
{
	static struct serial_number last_serial_number;
	static struct epoll_event ev;
	struct input_device *dev;
	size_t off;
	int r;

	dev = ecalloc(1u, sizeof(*dev));

	dev->type = INPUT_DEVICE;
	dev->path = path;
	dev->refcount = 1u;
	dev->prev = NULL;
	dev->next = NULL;

	last_serial_number.high += (uint64_t)(!++last_serial_number.low);
	memcpy(&dev->serial_number, &last_serial_number, sizeof(last_serial_number));

	dev->fd = open(path, O_RDWR);
	if (dev->fd < 0) {
		weprintf("open %s O_RDWR:", path);
		free(dev);
		return -1;
	}

	if (ioctl(dev->fd, EVIOCGID, &dev->id) < 0) {
		weprintf("ioctl %s EVIOCGID:", path);
	fail:
		close(dev->fd);
		free(dev);
		return -1;
	}

	if ((r = ioctl(dev->fd, EVIOCGNAME(sizeof(dev->name)), &dev->name)) < 0) {
		weprintf("ioctl %s EVIOCGNAME(%zu):", path, sizeof(dev->name));
		goto fail;
	}
	if ((size_t)r >= sizeof(dev->name))
		r = (int)sizeof(dev->name) - 1;
	dev->name[r] = '\0';
	off = strlen(hostname) + 1u;
	off = MIN(off, sizeof(dev->name) - 1u);
	memmove(&dev->name[off], dev->name, MIN((size_t)r, sizeof(dev->name) - 1u - off));
	memcpy(dev->name, hostname, --off);
	dev->name[off] = '!';
	clean_text(dev->name);

	if (ioctl(dev->fd, EVIOCGBIT(EV_KEY, sizeof(dev->ev_key_have)), dev->ev_key_have) < 0) {
		weprintf("ioctl %s EVIOCGBIT(EV_KEY, %zu):", path, sizeof(dev->ev_key_have));
		goto fail;
	}
	dev->ev_key_end = get_map_end(dev->ev_key_have, ELEMSOF(dev->ev_key_have));

	if (ioctl(dev->fd, EVIOCGBIT(EV_REL, sizeof(dev->ev_led_have)), dev->ev_rel_have) < 0) {
		weprintf("ioctl %s EVIOCGBIT(EV_REL, %zu):", path, sizeof(dev->ev_rel_have));
		goto fail;
	}
	dev->ev_rel_end = get_map_end(dev->ev_rel_have, ELEMSOF(dev->ev_rel_have));

	if (ioctl(dev->fd, EVIOCGBIT(EV_LED, sizeof(dev->ev_led_have)), dev->ev_led_have) < 0) {
		weprintf("ioctl %s EVIOCGBIT(EV_LED, %zu):", path, sizeof(dev->ev_led_have));
		goto fail;
	}
	dev->ev_led_end = get_map_end(dev->ev_led_have, ELEMSOF(dev->ev_led_have));

	if (ioctl(dev->fd, EVIOCGKEY(sizeof(dev->ev_key_active)), dev->ev_key_active) < 0) {
		weprintf("ioctl %s EVIOCGKEY(%zu):", path, sizeof(dev->ev_key_active));
		goto fail;
	}

	if (ioctl(dev->fd, EVIOCGLED(sizeof(dev->ev_led_active)), dev->ev_led_active) < 0) {
		weprintf("ioctl %s EVIOCGLED(%zu):", path, sizeof(dev->ev_led_active));
		goto fail;
	}

	if (ioctl(dev->fd, EVIOCGRAB, IOCTL_TRUE) < 0) {
		weprintf("ioctl %s EVIOCGRAB IOCTL_TRUE:", path);
		goto fail;
	}

	ev.events = EPOLLIN;
	ev.data.ptr = dev;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, dev->fd, &ev)) {
		weprintf("epoll_ctl <epoll> EPOLL_CTL_ADD %s {.events=EPOLLIN}:", path);
		goto fail;
	}

	ADD_BEFORE(dev, &input_devices_tail);

	dev->local_output = clone_input_device(dev);
	if (!dev->local_output) {
		close_input_device(dev);
		return -1;
	}

	return 0;
}


void
close_input_device(struct input_device *dev)
{
	uint32_t serial_number[4];
	unsigned char msg[3u + sizeof(serial_number)];
	unsigned char *clt_msg;
	size_t msglen;
	struct head *iterator;
	struct client *clt;
	uint16_t u16;

	file_closed = 1;

	if (!dev->dead) {
		dev->dead = 1u;

		if (ioctl(dev->fd, EVIOCGRAB, IOCTL_FALSE) < 0)
			weprintf("ioctl %s EVIOCGRAB IOCTL_FALSE:", dev->path);
		close(dev->fd);

		if (dev->local_output) {
			dev->local_output->local_input = NULL;
			close_output_device(dev->local_output);
		}

		msglen = format_serial_number(&msg[3u], &dev->serial_number);
		u16 = htons((uint16_t)msglen);
		memcpy(msg, &u16, 2u);
		msg[2u] = (unsigned char)REMOVED_DEVICE;
		msglen += 3u;

		for (EACH_CLIENT(&clt, &iterator)) {
			if (!allocate_message(&clt_msg, clt, msglen)) {
				memcpy(clt_msg, msg, msglen);
				if (send_message(clt, 0, 0))
					close_client(clt);
			}
		}
	}

	if (!dev->refcount || !--dev->refcount) {
		UNLINK(dev);
		free(dev);
	}
}


int
read_input_device(struct input_device *dev)
{
	struct input_event ev, ev_template;
	struct client *clt;
	ssize_t r;

again:
	r = read(dev->fd, &ev, sizeof(ev));
	if (r <= 0) {
		if (!r)
			errno = ENOENT;
		if (errno == EINTR)
			goto again;
	fail:
		weprintf("read %s:", dev->path);
		return -1;
	}
	if ((size_t)r != sizeof(ev)) {
		errno = EBADF;
		goto fail;
	}

	switch (ev.type) {
	case EV_SYN:
		switch (ev.code) {
		case SYN_REPORT:
			break;
		case SYN_DROPPED:
			ev_template = ev;
			if (sync_keys(dev, &ev_template) ||
			    sync_leds(dev, &ev_template))
				return -1;
			ev.code = SYN_REPORT;
			break;
		default:
			return 0;
		}
		break;

	case EV_KEY:
		if (!IS_IN_RANGE(ev.code, dev->ev_key) || !IS_SET(ev.code, dev->ev_key_have))
			return 0;
		if ((IS_SET(ev.code, dev->ev_key_active) ^ (uint32_t)ev.value) != 1u)
			return 0;
		if (ev.value && is_switch_trigger(dev, ev.code)) {
			cycle_client(dev);
			return 0;
		}
		WORD_V(ev.code, dev->ev_key_active) ^= BIT_V(ev.code, dev->ev_key_active);
		break;

	case EV_REL:
		if (!IS_IN_RANGE(ev.code, dev->ev_rel) || !IS_SET(ev.code, dev->ev_rel_have))
			return 0;
		break;

	case EV_LED:
		if (!IS_IN_RANGE(ev.code, dev->ev_led) || !IS_SET(ev.code, dev->ev_led_have))
			return 0;
		if ((IS_SET(ev.code, dev->ev_led_active) ^ (uint32_t)ev.value) != 1u)
			return 0;
		WORD_V(ev.code, dev->ev_led_active) ^= BIT_V(ev.code, dev->ev_led_active);
		return 0;

	default:
		return 0;
	}

	switch (send_event(dev, &ev, 0, ev.type != EV_SYN)) {
	case -1:
		return -1;
	case 0:
		if (!dev->client)
			ABORT();
		clt = dev->client;
		dev->client = NULL;
		close_client(clt);
		return sync_input_device(dev);
	case 1:
		return 0;
	default:
		ABORT();
	}
}


int
sync_input_device(struct input_device *dev)
{
	static struct input_event ev;
	size_t i, j, code;
	unsigned long int active;
	int any;

	if (!dev->local_output)
		return 0;

	ev.type = EV_LED;
	any = 0;
	for (i = 0u; i < dev->ev_led_end; i++) {
		if (dev->ev_led_active[i] == dev->local_output->ev_led_active[i])
			continue;
		for (j = 0u; j < BITSOF(*dev->ev_led_active); j++) {
			active = (dev->local_output->ev_led_active[i] >> j) & 1u;
			if (((dev->ev_led_active[i] >> j) & 1u) != active)
				continue;
			code = i * BITSOF(*dev->local_output->ev_led_active) + j;
			ev.code = (uint16_t)code;
			ev.value = (int32_t)active;
			if (input_event_checked(dev, &ev))
				return -1;
		}
		dev->ev_led_active[i] = dev->local_output->ev_led_active[i];
		any = 1;
	}
	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (input_event_checked(dev, &ev))
			return -1;
	}

	ev.type = EV_KEY;
	any = 0;
	for (i = 0u; i < dev->ev_key_end; i++) {
		if (!dev->ev_key_active[i])
			continue;
		for (j = 0u; j < BITSOF(*dev->ev_key_active); j++) {
			active = (dev->ev_key_active[i] >> j) & 1u;
			if (!active)
				continue;
			code = i * BITSOF(*dev->ev_key_active) + j;
			ev.code = (uint16_t)code;
			ev.value = (int32_t)active;
			if (output_event(dev->local_output, &ev))
				return -1;
		}
		any = 1;
	}
	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (output_event(dev->local_output, &ev))
			return -1;
	}

	return 0;
}


int
send_active_input_device_inputs(struct input_device *dev, int as_release)
{
	struct input_event ev = {
		.type = EV_KEY,
		.value = !as_release,
	};
	size_t i, j, code;
	int any = 0;

	for (i = 0u; i < dev->ev_key_end; i++) {
		if (!dev->ev_key_active[i])
			continue;
		for (j = 0u; j < BITSOF(*dev->ev_key_active); j++) {
			if (!((dev->ev_key_active[i] >> j) & 1u))
				continue;
			code = i * BITSOF(*dev->ev_key_active) + j;
			ev.code = (uint16_t)code;
			if (send_event(dev, &ev, 1, 1) < 1)
				return -1;
			any = 1;
		}
	}

	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (send_event(dev, &ev, 0, 0) < 1)
			return -1;
	}

	return 0;
}


int
sync_input_device_output(struct input_device *dev)
{
	struct input_event ev = {.type = EV_LED};
	size_t i, j, code;

	if (!dev->ev_led_end)
		return 0;

	if (dev->client)
		return send_led_state_request(dev->client, &dev->serial_number, 0, 0);

	for (i = 0u; i < dev->ev_led_end; i++) {
		for (j = 0u; j < BITSOF(*dev->local_output->ev_led_have); j++) {
			code = i * BITSOF(*dev->local_output->ev_led_have) + j;
			ev.code = (uint16_t)code;
			ev.value = (int64_t)IS_SET(code, dev->local_output->ev_led_active);
			if (input_event(dev, &ev))
				return -1;
		}
	}

	ev.type = EV_SYN;
	ev.code = SYN_REPORT;
	ev.value = 0;
	return input_event(dev, &ev);
}


int
input_event(struct input_device *dev, const struct input_event *ev)
{
	switch (ev->type) {
	case EV_SYN:
		if (ev->code != SYN_REPORT)
			return 0;
		break;

	case EV_LED:
		if (!IS_IN_RANGE(ev->code, dev->ev_led) || !IS_SET(ev->code, dev->ev_led_have))
			return 0;
		if ((IS_SET(ev->code, dev->ev_led_active) ^ (uint32_t)ev->value) != 1u)
			return 0;
		WORD_V(ev->code, dev->ev_led_active) ^= BIT_V(ev->code, dev->ev_led_active);
		break;

	default:
		return 0;
	}

	return input_event_checked(dev, ev);
}


int
input_event_checked(struct input_device *dev, const struct input_event *ev)
{
	ssize_t r;

again:
	r = write(dev->fd, ev, sizeof(*ev));
	if (r < 0) {
		if (errno == EINTR)
			goto again;
		weprintf("write %s:", dev->path);
	} else if ((size_t)r != sizeof(*ev)) {
		weprintf("write %s: write truncated", dev->path);
	} else {
		return 0;
	}
	return -1;
}


uint16_t
format_input_device(unsigned char *buf, const struct input_device *dev)
{
	size_t n = 0u;

	n += format_serial_number(&buf[n], &dev->serial_number);
	n += format_input_device_id(&buf[n], &dev->id);
	n += format_input_device_name(&buf[n], dev->name);

	n += format_ul_bitset(&buf[n], dev->ev_key_have, dev->ev_key_end);
	n += format_ul_bitset(&buf[n], dev->ev_rel_have, dev->ev_rel_end);
	n += format_ul_bitset(&buf[n], dev->ev_led_have, dev->ev_led_end);

	return (uint16_t)n;
}
