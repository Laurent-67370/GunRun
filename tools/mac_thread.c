/* macOS gives a new thread 512 KB of stack (Windows and Linux: 1 to 8 MB), and some of ours draw or encode whole pictures there. tools/mac.py lets
   every pthread_create of our own code (std::thread is one) come here: 8 MB, of which only what is touched is taken. */
#undef pthread_create
#include <pthread.h>
int slug_pthread_create(pthread_t *thread, const pthread_attr_t *given, void *(*run)(void *), void *with) {
    if (given) return pthread_create(thread, given, run, with);
    pthread_attr_t own;
    pthread_attr_init(&own);
    pthread_attr_setstacksize(&own, 8u << 20);
    const int error = pthread_create(thread, &own, run, with);
    pthread_attr_destroy(&own);
    return error;
}
