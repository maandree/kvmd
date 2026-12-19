/* See LICENSE file for copyright and license details. */
#include "common.h"


struct output_device *
open_output_device(void)
{
	static struct epoll_event ev;
	struct output_device *dev;

	dev = emalloc(sizeof(*dev));
	*dev = OUTPUT_DEVICE_INIT;

	dev->fd = open("/dev/uinput", O_RDWR);
	if (dev->fd < 0) {
		if (errno == ENODEV)
			weprintf("open /dev/uinput O_RDWR: %s; %s", strerror(ENODEV),
			         "probably unable to load kernel module 'uinput'");
		else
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
	uint16_t code;

	if (!end)
		return 0;

	if (ioctl(fd, UI_SET_EVBIT, IOCTL_NUMBER(set)) < 0) {
		weprintf("ioctl /dev/uinput UI_SET_EVBIT %s:", setname);
		return -1;
	}
	FOR_EACH_BIT_BEGIN(&code, bitset, end) {
		if (ioctl(fd, bitop, IOCTL_NUMBER(code)) < 0) {
			weprintf("ioctl /dev/uinput %s %u:", bitopname, code);
			return -1;
		}
	} FOR_EACH_BIT_END;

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
	int expect_more = 1;

	if (atomic_read(dev->fd, &ev, sizeof(ev), "/dev/uinput"))
		return -1;

	switch (ev.type) {
	case EV_SYN:
		if (ev.code == SYN_REPORT)
			expect_more = 0;
		else
			return 0;
		break;

	case EV_LED:
		if (!SHOULD_FLIP(ev.code, dev->ev_led, ev.value))
			return 0;
		FLIP(ev.code, dev->ev_led);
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
	struct input_event ev = {.type = EV_LED};
	int any = 0;

	FOR_EACH_BIT_BEGIN(&ev.code, dev->ev_led_have, dev->ev_led_end) {
		ev.value = EACH_BIT_IS_ACTIVE(dev->ev_led_active);
		if (output_event(dev, &ev))
			return -1;
		any = 1;
	} FOR_EACH_BIT_END;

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
	return atomic_write(dev->fd, ev, sizeof(*ev), "/dev/uinput");
}


int
send_led_state(const struct output_device *dev, struct client *clt)
{
	struct input_event ev = {.type = EV_LED};
	int any = 0;

	FOR_EACH_BIT_BEGIN(&ev.code, dev->ev_led_have, dev->ev_led_end) {
		ev.value = EACH_BIT_IS_ACTIVE(dev->ev_led_active);
		if (send_input_event(clt, &dev->serial_number, &ev, 1, 1))
			return -1;
		any = 1;
	} FOR_EACH_BIT_END;

	if (any) {
		ev.type = EV_SYN;
		ev.code = SYN_REPORT;
		ev.value = 0;
		if (send_input_event(clt, &dev->serial_number, &ev, 0, 0))
			return -1;
	}

	return 0;
}
