/* See LICENSE file for copyright and license details. */
#include <linux/uinput.h>
#include <sys/epoll.h>
#include <libsimple.h>
#include <libsimple-arg.h>


#if defined(__GNUC__)
# define PURE __attribute__((__pure__))
# define WUR __attribute__((__warn_unused_result__))
# define NORETURN __attribute__((__noreturn__))
#else
# define PURE
# define WUR
# define NORETURN
#endif


#define ABORT() (fprintf(stderr, "aborting at %s:%i\n", __FILE__, __LINE__), fflush(stderr), abort())

#ifdef TRACING_ENABLED
# define TRACEF(FMT, ...)\
	(fprintf(stderr, "trace at %s:%i (%s): "FMT"\n",\
	         __FILE__, __LINE__, __func__, __VA_ARGS__), fflush(stderr))
# define TRACE(TEXT)\
	(fprintf(stderr, "trace at at %s:%i (%s): %s\n",\
	         __FILE__, __LINE__, __func__, TEXT), fflush(stderr))
# define TRACEL()\
	(fprintf(stderr, "trace at at %s:%i (%s)\n",\
	         __FILE__, __LINE__, __func__), fflush(stderr))
#else
# define TRACEF(FMT, ...) ((void)0)
# define TRACE(TEXT)      ((void)0)
# define TRACEL()         ((void)0)
#endif

#define IOCTL_NUMBER(V) ((void *)(uintptr_t)(V))
#define IOCTL_FALSE     IOCTL_NUMBER(0)
#define IOCTL_TRUE      IOCTL_NUMBER(1)

#define BITSOF(WORD) (CHAR_BIT * sizeof(WORD))

#define WORD_I(WHAT, WHERE) ((WHAT) / BITSOF(*(WHERE)))
#define BIT_I(WHAT, WHERE)  ((WHAT) % BITSOF(*(WHERE)))
#define WORD_V(WHAT, WHERE) ((WHERE)[WORD_I(WHAT, WHERE)])
#define BIT_V(WHAT, WHERE)  (1ul << BIT_I(WHAT, WHERE))

#define IS_IN_RANGE(WHAT, WHERE) (WORD_I(WHAT, WHERE##_have) < (WHERE##_end))
#define IS_SET(WHAT, WHERE)      ((WORD_V(WHAT, WHERE) >> BIT_I(WHAT, WHERE)) & 1u)

#define REINTERPRET(HOW, WHAT)     ((HOW)(unsigned char *)(WHAT))
#define PREV_HEAD(WHENCE)          (REINTERPRET(struct head *, (WHENCE)->prev))
#define NEXT_HEAD(WHENCE)          (REINTERPRET(struct head *, (WHENCE)->next))
#define PREV_CLIENT(WHENCE)        (REINTERPRET(struct client *, (WHENCE)->prev))
#define NEXT_CLIENT(WHENCE)        (REINTERPRET(struct client *, (WHENCE)->next))
#define PREV_INPUT_DEVICE(WHENCE)  (REINTERPRET(struct input_device *, (WHENCE)->prev))
#define NEXT_INPUT_DEVICE(WHENCE)  (REINTERPRET(struct input_device *, (WHENCE)->next))
#define PREV_OUTPUT_DEVICE(WHENCE) (REINTERPRET(struct output_device *, (WHENCE)->prev))
#define NEXT_OUTPUT_DEVICE(WHENCE) (REINTERPRET(struct output_device *, (WHENCE)->next))
#define HAS_NEXT(WHENCE)           (NEXT_HEAD(WHENCE)->next)
#define HAS_PREV(WHENCE)           (PREV_HEAD(WHENCE)->prev)

#define DISCARD_RESULT(TYPE, CALL) (*&(TYPE){0} = (CALL))

#define EACH_FROM(TYPE, VARIABLEP, START, ITERATORP)\
	*(ITERATORP) = NEXT_HEAD(START);\
	(*(ITERATORP))->next ?\
		(*(VARIABLEP) = REINTERPRET(TYPE, *(ITERATORP)),\
		 *(ITERATORP) = NEXT_HEAD(*(ITERATORP)),\
		 1): 0;\
	(void)0
#define EACH_CLIENT_FROM(VARIABLEP, START, ITERATORP)\
	EACH_FROM(struct client *, VARIABLEP, START, ITERATORP)
#define EACH_INPUT_DEVICE_FROM(VARIABLEP, START, ITERATORP)\
	EACH_FROM(struct input_device *, VARIABLEP, START, ITERATORP)
#define EACH_OUTPUT_DEVICE_FROM(VARIABLEP, START, ITERATORP)\
	EACH_FROM(struct output_device *, VARIABLEP, START, ITERATORP)
#define EACH_CLIENT(VARIABLEP, ITERATORP)\
	EACH_CLIENT_FROM(VARIABLEP, &clients_head, ITERATORP)
#define EACH_INPUT_DEVICE(VARIABLEP, ITERATORP)\
	EACH_INPUT_DEVICE_FROM(VARIABLEP, &input_devices_head, ITERATORP)
#define EACH_OUTPUT_DEVICE_IN(VARIABLEP, CLIENT, ITERATORP)\
	EACH_OUTPUT_DEVICE_FROM(VARIABLEP, &(CLIENT)->output_devices_head, ITERATORP)

#define INIT_LIST(PREFIX)\
	do {\
		(PREFIX##_head)->prev = NULL;\
		(PREFIX##_head)->next = (PREFIX##_tail);\
		(PREFIX##_tail)->prev = (PREFIX##_head);\
		(PREFIX##_tail)->next = NULL;\
	} while (0)

#define ADD_BEFORE(NODE, ANCHOR)\
	do {\
		(NODE)->prev = (ANCHOR)->prev;\
		(NODE)->next = (ANCHOR);\
		PREV_HEAD(NODE)->next = (NODE);\
		(ANCHOR)->prev = (NODE);\
	} while (0)

#define ADD_AFTER(NODE, ANCHOR)\
	do {\
		(NODE)->next = (ANCHOR)->next;\
		(NODE)->prev = (ANCHOR);\
		NEXT_HEAD(NODE)->prev = (NODE);\
		(ANCHOR)->next = (NODE);\
	} while (0)

#define UNLINK(NODE)\
	do {\
		if ((NODE)->prev) {\
			PREV_HEAD(NODE)->next = (NODE)->next;\
			NEXT_HEAD(NODE)->prev = (NODE)->prev;\
		}\
	} while (0)

#define BUFFER_SIZE_NEW_DEVICE\
	(2u * sizeof(uint64_t) + 4u * sizeof(uint16_t) + UINPUT_MAX_NAME_SIZE + 3u +\
	 ((size_t)KEY_MAX / BITSOF(unsigned long int) + 1u) * sizeof(unsigned long int) +\
	 ((size_t)REL_MAX / BITSOF(unsigned long int) + 1u) * sizeof(unsigned long int) +\
	 ((size_t)LED_MAX / BITSOF(unsigned long int) + 1u) * sizeof(unsigned long int))

#define BUFFER_SIZE_REMOVED_DEVICE\
	(2u * sizeof(uint64_t))

#define BUFFER_SIZE_INPUT_EVENT\
	(2u * sizeof(uint64_t) + 1u * sizeof(uint32_t) + 2u * sizeof(uint16_t))

#define BUFFER_SIZE_LED_STATE_REQUEST\
	(2u * sizeof(uint64_t))

#define BUFFER_SIZE_ACTIVE\
	(3u + MAX(MAX(BUFFER_SIZE_NEW_DEVICE,\
	              BUFFER_SIZE_REMOVED_DEVICE),\
	          MAX(BUFFER_SIZE_INPUT_EVENT,\
	              BUFFER_SIZE_LED_STATE_REQUEST)))


enum event {
	NEW_DEVICE,
	REMOVED_DEVICE,
	INPUT_EVENT,
	LED_STATE_REQUEST
};

enum protocol_status {
	HOSTNAME,
	ACTIVE,
	ACTIVE_NEW_DEVICE
	/* TODO need state for when flushing messages, but the .output_state.s.active.buffer could be used while it has room */
};

enum file_type {
	CLIENT,
	INPUT_DEVICE,
	OUTPUT_DEVICE,
	SERVER
};

struct serial_number {
	uint64_t high;
	uint64_t low;
};

struct message {
	struct message *next;
	size_t length;
	size_t sent;
	unsigned char data[];
};

struct head {
	enum file_type type;
	int fd;
	void *prev;
	void *next;
};

struct client {
	enum file_type type;
	int fd;
	void *prev;
	void *next;
	char hostname[16];
	struct head output_devices_head;
	struct head output_devices_tail;
	struct message *messages_head;
	struct message *messages_tail;
	uint8_t output_polling;
	struct {
		enum protocol_status status;
		union {
			struct {
				uint8_t sent;
			} hostname;
			struct {
				unsigned char buffer[BUFFER_SIZE_ACTIVE];
				struct input_device *new_input_device;
				uint16_t size;
				uint16_t sent;
			} active;
		} s;
	} output_state;
	struct {
		enum protocol_status status;
		union {
			struct {
				uint8_t received;
			} hostname;
			struct {
				unsigned char buffer[BUFFER_SIZE_ACTIVE];
				uint16_t received;
			} active;
		} s;
	} input_state;
};

struct input_device {
	enum file_type type;
	int fd;
	void *prev;
	void *next;
	struct serial_number serial_number;
	unsigned long int ev_key_active[(size_t)KEY_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_led_active[(size_t)LED_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_key_have[(size_t)KEY_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_rel_have[(size_t)REL_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_led_have[(size_t)LED_MAX / BITSOF(unsigned long int) + 1u];
	size_t refcount;
	uint8_t dead;
	uint8_t ev_key_end;
	uint8_t ev_rel_end;
	uint8_t ev_led_end;
	struct input_id id;
	char name[UINPUT_MAX_NAME_SIZE];
	const char *path;
	struct client *client;
	struct output_device *local_output;
};

struct output_device {
	enum file_type type;
	int fd;
	void *prev;
	void *next;
	struct serial_number serial_number;
	unsigned long int ev_led_active[(size_t)LED_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_led_have[(size_t)LED_MAX / BITSOF(unsigned long int) + 1u];
	uint8_t ev_led_end;
	struct client *client;
	struct input_device *local_input;
};

struct server {
	enum file_type type;
	int fd;
	uint16_t port;
};

struct input_device_info {
	struct uinput_setup setup;
	struct serial_number serial_number;
	unsigned long int ev_key_have[(size_t)KEY_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_rel_have[(size_t)REL_MAX / BITSOF(unsigned long int) + 1u];
	unsigned long int ev_led_have[(size_t)LED_MAX / BITSOF(unsigned long int) + 1u];
	uint8_t ev_key_end, ev_rel_end, ev_led_end;
};


/* kvmd.c */
extern char hostname[16];
extern int epoll_fd;
extern int file_closed;
extern struct head clients_head;
extern struct head clients_tail;
extern struct head input_devices_head;
extern struct head input_devices_tail;
NORETURN void kvmd_usage(void);
void cycle_client(struct input_device *triggered_by);


/* client.c */
WUR int add_client(int fd);
WUR int open_client(char *address);
WUR int write_client(struct client *clt);
WUR int read_client(struct client *clt);
void close_client(struct client *clt);
WUR int allocate_message(unsigned char **msg_out, struct client *clt, size_t msglen);
WUR int send_message(struct client *clt, int have_more, int expect_more);


/* input_device.c */
WUR int open_input_device(const char *path);
void close_input_device(struct input_device *dev);
WUR int read_input_device(struct input_device *dev);
WUR int sync_input_device(struct input_device *dev);
WUR int send_active_input_device_inputs(struct input_device *dev, int as_release);
WUR int sync_input_device_output(struct input_device *dev);
WUR int input_event(struct input_device *dev, const struct input_event *ev);
WUR uint16_t format_input_device(unsigned char *buf, const struct input_device *dev);
WUR int input_event_checked(struct input_device *dev, const struct input_event *ev);


/* output_device.c */
WUR struct output_device *open_output_device(void);
WUR struct output_device *clone_input_device(struct input_device *idev);
WUR int parse_input_device(struct input_device_info *info_out, const unsigned char *msg, size_t msglen);
WUR int new_output_device(struct client *clt, const struct input_device_info *info);
void close_output_device(struct output_device *dev);
WUR int read_output_device(struct output_device *dev);
WUR int sync_output_device(struct output_device *dev);
WUR int output_event(struct output_device *dev, const struct input_event *ev);


/* protocol.c */
WUR size_t format_serial_number(unsigned char *buf, const struct serial_number *serial_number);
WUR int parse_serial_number(struct serial_number *serial_number_out, const unsigned char **msgp, size_t *msglenp);
WUR size_t format_input_device_id(unsigned char *buf, const struct input_id *id);
WUR int parse_input_device_id(struct input_id *id_out, const unsigned char **msgp, size_t *msglenp);
WUR size_t format_input_device_name(unsigned char *buf, const char name[UINPUT_MAX_NAME_SIZE]);
WUR int parse_input_device_name(char name_out[UINPUT_MAX_NAME_SIZE], const unsigned char **msgp, size_t *msglenp);
WUR size_t format_ul_bitset(unsigned char *buf, const unsigned long int *bitset, size_t end);
WUR int parse_ul_bitset(unsigned long int *bitset_out, uint8_t *end_out, size_t limit, const unsigned char **msgp, size_t *msglenp);
WUR size_t format_input_event(unsigned char *buf, const struct serial_number *serial_number, const struct input_event *ev);
WUR int send_input_event(struct client *client, const struct serial_number *serial_number, const struct input_event *ev,
                         int have_more, int expect_more);
WUR int send_led_state_request(struct client *client, const struct serial_number *serial_number, int have_more, int expect_more);


/* server.c */
WUR struct server *open_server(uint16_t port);
void close_server(struct server *srv);
void read_server(struct server *srv);


/* util.c */
void clean_text(char *text);
WUR PURE int is_text_clean(const char *text);
WUR int parse_port(uint16_t *port_out, const char *s);
#ifdef TRACING_ENABLED
const char *event_to_string(const struct input_event *ev);
#endif
