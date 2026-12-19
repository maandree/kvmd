/* See LICENSE file for copyright and license details. */
#include "common.h"


#define READ(OUTPUT, AMOUNT)\
	do {\
		if (*msglenp < (AMOUNT))\
			return -1;\
		memcpy((OUTPUT), *msgp, (AMOUNT));\
		*msgp = &(*msgp)[AMOUNT];\
		*msglenp -= (AMOUNT);\
	} while (0)


size_t
format_serial_number(unsigned char *buf, const struct serial_number *serial_number)
{
	uint32_t u32[4];

	u32[0] = (uint32_t)(serial_number->high >> 32);
	u32[1] = (uint32_t)serial_number->high;
	u32[2] = (uint32_t)(serial_number->low >> 32);
	u32[3] = (uint32_t)serial_number->low;
	u32[0] = htonl(u32[0]);
	u32[1] = htonl(u32[1]);
	u32[2] = htonl(u32[2]);
	u32[3] = htonl(u32[3]);

	memcpy(buf, u32, 4u * sizeof(*u32));
	return 4u * sizeof(*u32);
}


int
parse_serial_number(struct serial_number *serial_number_out, const unsigned char **msgp, size_t *msglenp)
{
	uint32_t u32[4];

	READ(u32, 4u * sizeof(*u32));
	u32[0] = ntohl(u32[0]);
	u32[1] = ntohl(u32[1]);
	u32[2] = ntohl(u32[2]);
	u32[3] = ntohl(u32[3]);
	serial_number_out->high = ((uint64_t)u32[0] << 32) | (uint64_t)u32[1];
	serial_number_out->low  = ((uint64_t)u32[2] << 32) | (uint64_t)u32[3];

	return 0;
}


size_t
format_input_device_id(unsigned char *buf, const struct input_id *id)
{
	uint16_t u16[4];

	u16[0] = htons(id->bustype);
	u16[1] = htons(id->vendor);
	u16[2] = htons(id->product);
	u16[3] = htons(id->version);

	memcpy(buf, u16, 4u * sizeof(*u16));
	return 4u * sizeof(*u16);
}


int
parse_input_device_id(struct input_id *id_out, const unsigned char **msgp, size_t *msglenp)
{
	uint16_t u16[4];

	READ(u16, 4u * sizeof(*u16));
	id_out->bustype = ntohs(u16[0]);
	id_out->vendor  = ntohs(u16[1]);
	id_out->product = ntohs(u16[2]);
	id_out->version = ntohs(u16[3]);

	return 0;
}


size_t
format_input_device_name(unsigned char *buf, const char name[UINPUT_MAX_NAME_SIZE])
{
	memcpy(buf, name, UINPUT_MAX_NAME_SIZE);
	return UINPUT_MAX_NAME_SIZE;
}


int
parse_input_device_name(char name_out[UINPUT_MAX_NAME_SIZE], const unsigned char **msgp, size_t *msglenp)
{
	READ(name_out, UINPUT_MAX_NAME_SIZE);
	name_out[UINPUT_MAX_NAME_SIZE - 1u] = '\0';
	if (!is_text_clean(name_out))
		return -1;
	return 0;
}


size_t
format_ul_bitset(unsigned char *buf, const unsigned long int *bitset, size_t end)
{
	size_t i, j, n = 0u;
	uint32_t u32;

	buf[n++] = (unsigned char)(end * (sizeof(*bitset) / sizeof(u32)));

	for (i = 0u; i < end; i++) {
		for (j = 0u; j < BITSOF(*bitset); j += BITSOF(u32)) {
			u32 = (uint32_t)(bitset[i] >> j);
			u32 = htonl(u32);
			memcpy(&buf[n], &u32, sizeof(u32));
			n += sizeof(u32);
		}
	}

	return n;
}


int
parse_ul_bitset(unsigned long int *bitset_out, uint8_t *end_out, size_t limit, const unsigned char **msgp, size_t *msglenp)
{
	uint32_t u32;
	size_t chunks_per_word = sizeof(unsigned long int) / sizeof(u32);
	size_t hard_end = (limit - 1u) / BITSOF(unsigned long int) + 1u;
	size_t end, i, w, s, n = 0u;
	size_t len;

	if (!*msglenp)
		return -1;

	end = (size_t)(uint8_t)(*msgp)[n++];
	if (end * sizeof(u32) > *msglenp - n)
		return -1;
	len = end * sizeof(u32) + n;
	end = MIN(end, hard_end * chunks_per_word);

	memset(bitset_out, 0, hard_end * sizeof(unsigned long int));

	for (i = 0u, w = 0u, s = 0u; i < end; i++) {
		memcpy(&u32, &(*msgp)[n], sizeof(u32));
		n += sizeof(u32);
		u32 = ntohl(u32);

		if (limit >= 32u) {
			limit -= 32u;
		} else {
			u32 &= ((uint32_t)1u << limit) - 1u;
			limit = 0u;
		}

		bitset_out[w] |= (unsigned long int)u32 << s;

		s += BITSOF(u32);
		if (s == BITSOF(*bitset_out)) {
			w += 1u;
			s = 0u;
		}
	}

	*end_out = (uint8_t)((end + chunks_per_word - 1u) / chunks_per_word);
	*msgp = &(*msgp)[len];
	*msglenp -= len;
	return 0;
}


size_t
format_input_event(unsigned char *buf, const struct serial_number *serial_number, const struct input_event *ev)
{
	uint32_t u32[1];
	uint16_t u16[2];
	size_t n = 0u;

	n += format_serial_number(&buf[n], serial_number);

	u16[0] = htons(ev->type);
	u16[1] = htons(ev->code);
	memcpy(&buf[n], u16, 2u * sizeof(*u16));
	n += 2u * sizeof(*u16);

	u32[0] = (uint32_t)ev->value;
	u32[0] = htonl(u32[0]);
	memcpy(&buf[n], u32, 1u * sizeof(*u32));
	n += 1u * sizeof(*u32);

	return n;
}


int
parse_input_event(struct serial_number *serial_number_out, struct input_event *ev_out, const unsigned char **msgp, size_t *msglenp)
{
	uint32_t u32[1];
	uint16_t u16[2];

	memset(ev_out, 0, sizeof(*ev_out));
	if (parse_serial_number(serial_number_out, msgp, msglenp))
		return -1;

	READ(u16, 2u * sizeof(*u16));
	ev_out->code = ntohs(u16[1]);
	ev_out->type = ntohs(u16[0]);

	READ(u32, 1u * sizeof(*u32));
	u32[0] = ntohl(u32[0]);
	ev_out->value = (int32_t)u32[0];

	return 0;
}


int
send_input_event(struct client *client, const struct serial_number *serial_number, const struct input_event *ev,
                 int have_more, int expect_more)
{
	unsigned char *msg;
	uint16_t u16;
	size_t n = 2u;

	if (allocate_message(&msg, client, 3u + BUFFER_SIZE_INPUT_EVENT))
		return -1;

	msg[n++] = (unsigned char)INPUT_EVENT;
	n += format_input_event(&msg[n], serial_number, ev);
	u16 = (uint16_t)(n - 3u);
	u16 = htons(u16);
	memcpy(&msg[0u], &u16, sizeof(u16));

	if (n != 3u + BUFFER_SIZE_INPUT_EVENT)
		ABORT();

	return send_message(client, have_more, expect_more);
}


int
send_led_state_request(struct client *client, const struct serial_number *serial_number, int have_more, int expect_more)
{
	unsigned char *msg;
	uint16_t u16;
	size_t n = 2u;

	if (allocate_message(&msg, client, 3u + BUFFER_SIZE_LED_STATE_REQUEST))
		return -1;

	msg[n++] = (unsigned char)LED_STATE_REQUEST;
	n += format_serial_number(&msg[n], serial_number);
	u16 = (uint16_t)(n - 3u);
	u16 = htons(u16);
	memcpy(&msg[0u], &u16, sizeof(u16));

	if (n != 3u + BUFFER_SIZE_LED_STATE_REQUEST)
		ABORT();

	return send_message(client, have_more, expect_more);
}
