/* See LICENSE file for copyright and license details. */
#include "common.h"


struct output_device *
open_output_device(void)
{
	static struct epoll_event ev;
	struct output_device *dev;

	dev = ecalloc(1u, sizeof(*dev));

	dev->type = OUTPUT_DEVICE;
	dev->client = NULL;
	dev->local_input = NULL;
	dev->prev = NULL;
	dev->next = NULL;

	dev->fd = open("/dev/uinput", O_RDWR);
	if (dev->fd < 0) {
		weprintf("open /dev/uinput O_RDWR:");
		free(dev);
		return NULL;
	}

	ev.events = EPOLLIN;
	ev.data.ptr = dev;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, dev->fd, &ev)) {
		weprintf("epoll_ctl <epoll> EPOLL_CTL_ADD /dev/uinput {.events=EPOLLIN}:");
		close(dev->fd);
		free(dev);
		return NULL;
	}

	return dev;
}


WUR static int
register_bitset(int fd, int set, const char *setname,
                unsigned long int bitop, const char *bitopname,
                const unsigned long int *bitset, size_t end)
{
	size_t i, j, code;

	if (!end)
		return 0;

	if (ioctl(fd, UI_SET_EVBIT, IOCTL_NUMBER(set)) < 0) {
		weprintf("ioctl /dev/uinput UI_SET_EVBIT %s:", setname);
		return -1;
	}
	for (i = 0u; i < end; i++) {
		if (!bitset[i])
			continue;
		for (j = 0u; j < BITSOF(*bitset); j++) {
			if (!((bitset[i] >> j) & 1u))
				continue;
			code = i * BITSOF(*bitset) + j;
			if (ioctl(fd, bitop, IOCTL_NUMBER(code)) < 0) {
				weprintf("ioctl /dev/uinput %s %zu:", bitopname, code);
				return -1;
			}
		}
	}

	return 0;
}


WUR static int
register_keys(int fd, const unsigned long int *bitset, size_t end)
{
	return register_bitset(fd, EV_KEY, "EV_KEY", UI_SET_KEYBIT, "UI_SET_KEYBIT", bitset, end);
}


WUR static int
register_rels(int fd, const unsigned long int *bitset, size_t end)
{
	return register_bitset(fd, EV_REL, "EV_REL", UI_SET_RELBIT, "UI_SET_RELBIT", bitset, end);
}


WUR static int
register_leds(int fd, const unsigned long int *bitset, size_t end)
{
	return register_bitset(fd, EV_LED, "EV_LED", UI_SET_LEDBIT, "UI_SET_LEDBIT", bitset, end);
}


struct output_device *
clone_input_device(struct input_device *idev)
{
	struct output_device *odev;
	struct uinput_setup setup;

	odev = open_output_device();
	if (!odev)
		return NULL;

	if (register_keys(odev->fd, idev->ev_key_have, idev->ev_key_end) ||
	    register_rels(odev->fd, idev->ev_rel_have, idev->ev_rel_end) ||
	    register_leds(odev->fd, idev->ev_led_have, idev->ev_led_end))
		goto fail;

	memcpy(odev->ev_led_have, idev->ev_led_have, idev->ev_led_end * sizeof(*idev->ev_led_have));
	memcpy(odev->ev_led_active, idev->ev_led_active, idev->ev_led_end * sizeof(*idev->ev_led_active));

	memset(&setup, 0, sizeof(setup));
	setup.id = idev->id;
	memcpy(setup.name, idev->name, sizeof(idev->name));
	if (ioctl(odev->fd, UI_DEV_SETUP, &setup) < 0) {
		weprintf("ioctl /dev/uinput UI_DEV_SETUP:");
		goto fail;
	}

	if (ioctl(odev->fd, UI_DEV_CREATE) < 0) {
		weprintf("ioctl /dev/uinput UI_DEV_CREATE:");
		goto fail;
	}

	memcpy(&odev->serial_number, &idev->serial_number, sizeof(idev->serial_number));

	if (sync_output_device(odev))
		goto fail_destroy;

	odev->local_input = idev;
	return odev;

fail_destroy:
	close_output_device(odev);
	return NULL;

fail:
	close(odev->fd);
	free(odev);
	return NULL;
}


int
parse_input_device(struct input_device_info *info_out, const unsigned char *msg, size_t msglen)
{
	memset(&info_out->setup, 0, sizeof(info_out->setup));

	if (parse_serial_number(&info_out->serial_number, &msg, &msglen) ||
	    parse_input_device_id(&info_out->setup.id, &msg, &msglen) ||
	    parse_input_device_name(info_out->setup.name, &msg, &msglen) ||
	    parse_ul_bitset(info_out->ev_key_have, &info_out->ev_key_end, KEY_CNT, &msg, &msglen) ||
	    parse_ul_bitset(info_out->ev_rel_have, &info_out->ev_rel_end, REL_CNT, &msg, &msglen) ||
	    parse_ul_bitset(info_out->ev_led_have, &info_out->ev_led_end, LED_CNT, &msg, &msglen) ||
	    msglen)
		return -1;

	return 0;
}


int
new_output_device(struct client *clt, const struct input_device_info *info)
{
	struct output_device *dev;

	dev = open_output_device();
	if (!dev)
		return -1;

	dev->serial_number = info->serial_number;
	dev->client = clt;
	dev->ev_led_end = info->ev_led_end;
	memcpy(dev->ev_led_have, info->ev_led_have, info->ev_led_end * sizeof(*info->ev_led_have));

	if (register_keys(dev->fd, info->ev_key_have, info->ev_key_end) ||
	    register_rels(dev->fd, info->ev_rel_have, info->ev_rel_end) ||
	    register_leds(dev->fd, info->ev_led_have, info->ev_led_end))
		goto fail;

	if (ioctl(dev->fd, UI_DEV_SETUP, &info->setup) < 0) {
		weprintf("ioctl /dev/uinput UI_DEV_SETUP:");
		goto fail;
	}

	if (ioctl(dev->fd, UI_DEV_CREATE) < 0) {
		weprintf("ioctl /dev/uinput UI_DEV_CREATE:");
		goto fail;
	}

	ADD_BEFORE(dev, &clt->output_devices_tail);

	if (sync_output_device(dev))
		goto fail;

	return 0;

fail:
	close_output_device(dev);
	return -1;
}


void
close_output_device(struct output_device *dev)
{
	file_closed = 1;
	UNLINK(dev);
	if (dev->local_input) {
		dev->local_input->local_output = NULL;
		close_input_device(dev->local_input);
	}
	if (ioctl(dev->fd, UI_DEV_DESTROY) < 0 && errno != ENODEV)
		weprintf("ioctl /dev/uinput UI_DEV_DESTROY:");
	close(dev->fd);
	free(dev);
}


int
read_output_device(struct output_device *dev)
{
	struct input_event ev;
	ssize_t r;
	int expect_more = 1;

again:
	r = read(dev->fd, &ev, sizeof(ev));
	if (r <= 0) {
		if (!r)
			errno = ENODEV;
		else if (errno == EINTR)
			goto again;
	fail:
		weprintf("read /dev/uinput:");
		return -1;
	}
	if ((size_t)r != sizeof(ev)) {
		errno = EBADF;
		goto fail;
	}

	switch (ev.type) {
	case EV_SYN:
		if (ev.code == SYN_REPORT)
			expect_more = 0;
		else
			return 0;
		break;

	case EV_LED:
		if (!IS_IN_RANGE(ev.code, dev->ev_led) || !IS_SET(ev.code, dev->ev_led_have))
			return 0;
		if ((IS_SET(ev.code, dev->ev_led_active) ^ (uint32_t)ev.value) != 1u)
			return 0;
		WORD_V(ev.code, dev->ev_led_active) ^= BIT_V(ev.code, dev->ev_led_active);
		break;

	default:
		return 0;
	}

	if (dev->client)
		return send_input_event(dev->client, &dev->serial_number, &ev, expect_more, 0);
	else if (dev->local_input)
		return input_event(dev->local_input, &ev);
	else
		return 0;
}


int
sync_output_device(struct output_device *dev)
{
	static struct input_event ev;
	size_t i, j, code;
	unsigned long int active;
	int any = 0;

	ev.type = EV_LED;
	for (i = 0u; i < dev->ev_led_end; i++) {
		if (!dev->ev_led_active[i])
			continue;
		for (j = 0u; j < BITSOF(*dev->ev_led_active); j++) {
			active = (dev->ev_led_active[i] >> j) & 1u;
			code = i * BITSOF(*dev->ev_led_active) + j;
			ev.code = (uint16_t)code;
			ev.value = (int32_t)active;
			if (output_event(dev, &ev))
				return -1;
		}
		any = 1;
	}

	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (output_event(dev, &ev))
			return -1;
	}
	return 0;
}


int
output_event(struct output_device *dev, const struct input_event *ev)
{
	ssize_t r;

again:
	r = write(dev->fd, ev, sizeof(*ev));
	if (r < 0) {
		if (errno == EINTR)
			goto again;
	fail:
		weprintf("write /dev/uinput:");
		return -1;
	}
	if ((size_t)r != sizeof(*ev)) {
		errno = EBADF;
		goto fail;
	}
	return 0;
}
