/* See LICENSE file for copyright and license details. */


#define WORD_I(WHAT, WHERE) ((WHAT) / BITSOF(*(WHERE)))
#define BIT_I(WHAT, WHERE)  ((WHAT) % BITSOF(*(WHERE)))
#define WORD_V(WHAT, WHERE) ((WHERE)[WORD_I(WHAT, WHERE)])
#define BIT_V(WHAT, WHERE)  (1ul << BIT_I(WHAT, WHERE))

#define IS_IN_RANGE(WHAT, WHERE) (WORD_I(WHAT, WHERE##_have) < (WHERE##_end))
#define IS_SET(WHAT, WHERE)      ((WORD_V(WHAT, WHERE) >> BIT_I(WHAT, WHERE)) & 1u)

#define HAVE_P(WHAT, WHERE) (IS_IN_RANGE(WHAT, WHERE) && IS_SET(WHAT, WHERE##_have))
#define FLIP(WHAT, WHERE)    (WORD_V(WHAT, WHERE##_active) ^= BIT_V(WHAT, WHERE##_active))

#define SHOULD_FLIP(WHAT, WHERE, VALUE)\
	(HAVE_P(WHAT, WHERE) && (IS_SET(WHAT, WHERE##_active) ^ (uint32_t)(VALUE)) == 1u)


#define FOR_EACH_BIT_BEGIN(CODEP, HAVE_SET, END)\
	do {\
		size_t for_each_bit_i, for_each_bit_j;\
		for (for_each_bit_i = 0u; for_each_bit_i < (END); for_each_bit_i++) {\
			if (!(HAVE_SET)[for_each_bit_i])\
				continue;\
			for (for_each_bit_j = 0u; for_each_bit_j < BITSOF(*(HAVE_SET)); for_each_bit_j++) {\
				if (!(((HAVE_SET)[for_each_bit_i] >> for_each_bit_j) & 1u))\
					continue;\
				*(CODEP) = (uint16_t)(for_each_bit_i * BITSOF(*(HAVE_SET)) + for_each_bit_j);

#define FOR_EACH_BIT_END\
			}\
		}\
	} while (0)


#define FOR_EACH_OUTDATED_BIT_BEGIN(CODEP, HAVE_SET, OLD_ACTIVE_SET, NEW_ACTIVE_SET, END)\
	do {\
		size_t for_each_bit_i, for_each_bit_j;\
		for (for_each_bit_i = 0u; for_each_bit_i < (END); for_each_bit_i++) {\
			if (!(HAVE_SET)[for_each_bit_i])\
				continue;\
			if ((OLD_ACTIVE_SET)[for_each_bit_i] == (NEW_ACTIVE_SET)[for_each_bit_i])\
				continue;\
			for (for_each_bit_j = 0u; for_each_bit_j < BITSOF(*(HAVE_SET)); for_each_bit_j++) {\
				if (!(((\
					((OLD_ACTIVE_SET)[for_each_bit_i] ^\
					 (NEW_ACTIVE_SET)[for_each_bit_i]) & (HAVE_SET)[for_each_bit_i]\
				       ) >> for_each_bit_j) & 1u))\
					continue;\
				*(CODEP) = (uint16_t)(for_each_bit_i * BITSOF(*(HAVE_SET)) + for_each_bit_j);

#define FOR_EACH_OUTDATED_BIT_END(OLD_ACTIVE_SET, NEW_ACTIVE_SET)\
			}\
			(OLD_ACTIVE_SET)[for_each_bit_i] = (NEW_ACTIVE_SET)[for_each_bit_i];\
		}\
	} while (0)


#define EACH_BIT_IS_ACTIVE(ACTIVE_SET) ((int32_t)(((ACTIVE_SET)[for_each_bit_i] >> for_each_bit_j) & 1u))
