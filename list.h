/* See LICENSE file for copyright and license details. */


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
