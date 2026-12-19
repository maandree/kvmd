/* See LICENSE file for copyright and license details. */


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
