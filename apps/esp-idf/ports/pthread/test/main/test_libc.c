// What IDF's own tests of pthread and newlib never reach. gcc's build of IDF's C passes every case: a case says what
// the C does, right or wrong.
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <malloc.h>
#include <pthread.h>
#include <reent.h>
#include <sched.h>
#include <semaphore.h>
#include <stdlib.h>
#include <string.h>
#include <sys/lock.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <time.h>
#include <unistd.h>
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_private/cache_utils.h"
#include "esp_pthread.h"
#include "esp_timer.h"
#include "driver/gptimer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "unity.h"

static struct timespec in_ms(int ms)
{
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    int64_t ns = t.tv_nsec + ms * 1000000LL;
    t.tv_sec += ns >= 0 ? ns / 1000000000 : -((-ns + 999999999) / 1000000000);
    t.tv_nsec = ((ns % 1000000000) + 1000000000) % 1000000000;
    return t;
}

// ---- timed waits: never early, and at most 3 ticks late ----

#define TIMED(name, setup, call, answer, cleanup) \
    TEST_CASE(name " ends on time", "[more]") \
    { \
        setup; \
        for (int ms = 1; ms < 40; ms += 3) { \
            struct timespec until = in_ms(ms); \
            int64_t from = esp_timer_get_time(); \
            answer; \
            int64_t took = esp_timer_get_time() - from; \
            TEST_ASSERT_GREATER_OR_EQUAL(ms * 1000 - 50, (int)took); \
            TEST_ASSERT_LESS_THAN(ms * 1000 + 4000, (int)took); \
        } \
        cleanup; \
    }

TIMED("sem_timedwait", sem_t s; sem_init(&s, 0, 0), , TEST_ASSERT_EQUAL(-1, sem_timedwait(&s, &until)); TEST_ASSERT_EQUAL(ETIMEDOUT, errno), sem_destroy(&s))
TIMED("pthread_cond_timedwait", pthread_cond_t c = PTHREAD_COND_INITIALIZER; pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER; pthread_mutex_lock(&m), ,
      TEST_ASSERT_EQUAL(ETIMEDOUT, pthread_cond_timedwait(&c, &m, &until)), pthread_mutex_unlock(&m); pthread_cond_destroy(&c); pthread_mutex_destroy(&m))

TEST_CASE("pthread_mutex_timedlock rounds down", "[more]")
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&m);
    for (int ms = 3; ms < 40; ms += 5) {
        struct timespec until = in_ms(ms);
        int64_t from = esp_timer_get_time();
        TEST_ASSERT_EQUAL(ETIMEDOUT, pthread_mutex_timedlock(&m, &until));
        int took = esp_timer_get_time() - from;
        TEST_ASSERT_GREATER_THAN(ms * 1000 - 2500, took);
        TEST_ASSERT_LESS_THAN(ms * 1000 + 1500, took);
    }
    pthread_mutex_unlock(&m);
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_timedlock(NULL, NULL));
    pthread_mutex_destroy(&m);
}

// ---- condition variables ----

static pthread_cond_t s_cond;
static pthread_mutex_t s_mutex;
static volatile int s_woken;

static void *cond_waiter(void *arg)
{
    pthread_mutex_lock(&s_mutex);
    struct timespec until = in_ms((int)arg);
    if ((arg ? pthread_cond_timedwait(&s_cond, &s_mutex, &until) : pthread_cond_wait(&s_cond, &s_mutex)) == 0) {
        s_woken++;
    }
    pthread_mutex_unlock(&s_mutex);
    return NULL;
}

TEST_CASE("condition variable: signal wakes, a waiter leaves the middle of the queue, busy", "[more]")
{
    pthread_t t[4];
    s_woken = 0;
    TEST_ASSERT_EQUAL(0, pthread_mutex_init(&s_mutex, NULL));
    TEST_ASSERT_EQUAL(0, pthread_cond_init(&s_cond, NULL));
    for (int i = 0; i < 4; i++) { // the second and the last give up
        TEST_ASSERT_EQUAL(0, pthread_create(&t[i], NULL, cond_waiter, (void *)((i & 1) ? 30 : 0)));
        vTaskDelay(2);
    }
    TEST_ASSERT_EQUAL(EBUSY, pthread_cond_destroy(&s_cond));
    vTaskDelay(60);
    TEST_ASSERT_EQUAL(0, s_woken);
    TEST_ASSERT_EQUAL(0, pthread_cond_signal(&s_cond));
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(1, s_woken);
    TEST_ASSERT_EQUAL(0, pthread_cond_broadcast(&s_cond));
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(2, s_woken);
    for (int i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }
    TEST_ASSERT_EQUAL(0, pthread_cond_destroy(&s_cond));
    TEST_ASSERT_EQUAL(0, s_cond);
    TEST_ASSERT_EQUAL(EINVAL, pthread_cond_destroy(&s_cond));
    TEST_ASSERT_EQUAL(EINVAL, pthread_cond_signal(&s_cond));
    TEST_ASSERT_EQUAL(EINVAL, pthread_cond_broadcast(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_cond_wait(NULL, &s_mutex));
    TEST_ASSERT_EQUAL(EINVAL, pthread_cond_init(NULL, NULL));
    pthread_cond_t never = PTHREAD_COND_INITIALIZER;
    TEST_ASSERT_EQUAL(0, pthread_cond_destroy(&never));
    pthread_mutex_destroy(&s_mutex);
}

int pthread_condattr_getpshared(const pthread_condattr_t *, int *);
int pthread_condattr_setpshared(pthread_condattr_t *, int);

TEST_CASE("condition variable attributes do nothing", "[more]")
{
    pthread_condattr_t a;
    int n;
    clockid_t c;
    TEST_ASSERT_EQUAL(ENOSYS, pthread_condattr_init(&a));
    TEST_ASSERT_EQUAL(ENOSYS, pthread_condattr_destroy(&a));
    TEST_ASSERT_EQUAL(ENOSYS, pthread_condattr_getpshared(&a, &n));
    TEST_ASSERT_EQUAL(ENOSYS, pthread_condattr_setpshared(&a, 0));
    TEST_ASSERT_EQUAL(ENOSYS, pthread_condattr_getclock(&a, &c));
    TEST_ASSERT_EQUAL(0, pthread_condattr_setclock(&a, CLOCK_MONOTONIC));
}

// ---- read-write locks ----

static pthread_rwlock_t s_rw;
static volatile int s_order;

static void *rw_reader(void *arg)
{
    pthread_rwlock_rdlock(&s_rw);
    *(int *)arg = ++s_order;
    pthread_rwlock_unlock(&s_rw);
    return NULL;
}
static void *rw_writer(void *arg)
{
    pthread_rwlock_wrlock(&s_rw);
    *(int *)arg = ++s_order;
    pthread_rwlock_unlock(&s_rw);
    return NULL;
}

TEST_CASE("read-write lock: a reader that waited lets a waiting writer first, and busy", "[more]")
{
    pthread_t r, w;
    int reader = 0, writer = 0;
    pthread_rwlockattr_t a = {0};
    s_order = 0;
    TEST_ASSERT_EQUAL(ENOSYS, pthread_rwlock_init(&s_rw, &a));
    TEST_ASSERT_EQUAL(0, pthread_rwlock_init(&s_rw, NULL));
    TEST_ASSERT_EQUAL(0, pthread_rwlock_wrlock(&s_rw));
    TEST_ASSERT_EQUAL(EBUSY, pthread_rwlock_destroy(&s_rw));
    pthread_create(&r, NULL, rw_reader, &reader);
    vTaskDelay(3);
    pthread_create(&w, NULL, rw_writer, &writer);
    vTaskDelay(3);
    TEST_ASSERT_EQUAL(0, pthread_rwlock_unlock(&s_rw));
    pthread_join(r, NULL);
    pthread_join(w, NULL);
    TEST_ASSERT_EQUAL(1, writer);
    TEST_ASSERT_EQUAL(2, reader);
    TEST_ASSERT_EQUAL(0, pthread_rwlock_rdlock(&s_rw));
    TEST_ASSERT_EQUAL(EBUSY, pthread_rwlock_destroy(&s_rw));
    pthread_create(&w, NULL, rw_writer, &writer);
    vTaskDelay(3);
    TEST_ASSERT_EQUAL(0, pthread_rwlock_tryrdlock(&s_rw)); // a waiting writer does not stop a new reader
    TEST_ASSERT_EQUAL(0, pthread_rwlock_unlock(&s_rw));
    TEST_ASSERT_EQUAL(EBUSY, pthread_rwlock_trywrlock(&s_rw));
    TEST_ASSERT_EQUAL(0, pthread_rwlock_unlock(&s_rw));
    pthread_join(w, NULL);
    TEST_ASSERT_EQUAL(0, pthread_rwlock_destroy(&s_rw));
}

// ---- threads and mutexes ----

static int s_once_runs;
static void once_routine(void) { s_once_runs++; }

TEST_CASE("pthread_once, equal, self, cancel, yield", "[more]")
{
    pthread_once_t once = PTHREAD_ONCE_INIT, bad = {0};
    s_once_runs = 0;
    TEST_ASSERT_EQUAL(0, pthread_once(&once, once_routine));
    TEST_ASSERT_EQUAL(0, pthread_once(&once, once_routine));
    TEST_ASSERT_EQUAL(1, s_once_runs);
    TEST_ASSERT_EQUAL(EINVAL, pthread_once(&bad, once_routine));
    TEST_ASSERT_EQUAL(EINVAL, pthread_once(&once, NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_once(NULL, once_routine));
    TEST_ASSERT_EQUAL(1, pthread_equal(5, 5));
    TEST_ASSERT_EQUAL(0, pthread_equal(5, 6));
    TEST_ASSERT_EQUAL(ENOSYS, pthread_cancel(5));
    TEST_ASSERT_EQUAL(0, sched_yield());
}

static pthread_t s_a, s_b;
static volatile int s_join_other, s_join_self, s_join_third;
static void *thread_b(void *arg)
{
    vTaskDelay(10); // a is joining us by now
    s_join_other = pthread_join(s_a, NULL);
    s_join_self = pthread_join(pthread_self(), NULL);
    return (void *)77;
}
static void *thread_a(void *arg)
{
    void *answer = NULL;
    s_b = (pthread_t)arg;
    pthread_join(s_b, &answer);
    return answer;
}
static void *thread_joins_self(void *arg) { s_join_self = pthread_join(pthread_self(), NULL); return NULL; }
static void *thread_quick(void *arg) { return (void *)pcTaskGetName(NULL)[0]; }

TEST_CASE("pthread_join and detach: what they refuse, and a thread that ended first", "[more]")
{
    void *answer = NULL;
    TEST_ASSERT_EQUAL(0, pthread_create(&s_b, NULL, thread_b, NULL));
    TEST_ASSERT_EQUAL(0, pthread_create(&s_a, NULL, thread_a, (void *)s_b));
    vTaskDelay(3);
    s_join_third = pthread_join(s_b, NULL);
    TEST_ASSERT_EQUAL(EINVAL, s_join_third);
    TEST_ASSERT_EQUAL(EINVAL, pthread_detach(s_b));
    vTaskDelay(15); // b has tried to join a by now
    TEST_ASSERT_EQUAL(0, pthread_join(s_a, &answer));
    TEST_ASSERT_EQUAL(77, (int)answer);
    TEST_ASSERT_EQUAL(EDEADLK, s_join_other);
    TEST_ASSERT_EQUAL(EINVAL, s_join_self); // a is joining b already, and IDF looks at that first
    answer = (void *)1;
    TEST_ASSERT_EQUAL(ESRCH, pthread_join(0x1234, &answer));
    TEST_ASSERT_EQUAL(0, (int)answer);
    TEST_ASSERT_EQUAL(0, pthread_create(&s_a, NULL, thread_joins_self, NULL));
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(EDEADLK, s_join_self);
    TEST_ASSERT_EQUAL(0, pthread_join(s_a, &answer));
    TEST_ASSERT_EQUAL(ESRCH, pthread_detach(0x1234));
    TEST_ASSERT_EQUAL(0, pthread_create(&s_a, NULL, thread_quick, NULL));
    vTaskDelay(5);
    TEST_ASSERT_EQUAL(0, pthread_join(s_a, &answer));
    TEST_ASSERT_EQUAL('p', (int)answer); // the default name, "pthread"
}

typedef struct { int priority, core; char name[16]; esp_pthread_cfg_t inner; int inner_answer; char inner_name[16]; } seen_t;
static void look(seen_t *s)
{
    s->priority = uxTaskPriorityGet(NULL);
    s->core = xTaskGetCoreID(NULL);
    strlcpy(s->name, pcTaskGetName(NULL), sizeof(s->name));
}
static void *thread_inner(void *arg) { strlcpy(((seen_t *)arg)->inner_name, pcTaskGetName(NULL), 16); return NULL; }
static void *thread_looks(void *arg)
{
    seen_t *s = arg;
    pthread_t t;
    look(s);
    s->inner_answer = esp_pthread_get_cfg(&s->inner);
    pthread_create(&t, NULL, thread_inner, s);
    pthread_join(t, NULL);
    return NULL;
}

TEST_CASE("a thread is made as esp_pthread_set_cfg said, and hands that on", "[more]")
{
    static seen_t s;
    pthread_t t;
    esp_pthread_cfg_t none, cfg = esp_pthread_get_default_config();
    TEST_ASSERT_EQUAL(CONFIG_PTHREAD_TASK_STACK_SIZE_DEFAULT, cfg.stack_size);
    TEST_ASSERT_EQUAL(CONFIG_PTHREAD_TASK_PRIO_DEFAULT, cfg.prio);
    TEST_ASSERT_FALSE(cfg.inherit_cfg);
    TEST_ASSERT_NULL(cfg.thread_name);
    TEST_ASSERT_EQUAL(tskNO_AFFINITY, cfg.pin_to_core);
    cfg.prio = 7;
    cfg.pin_to_core = CONFIG_FREERTOS_NUMBER_OF_CORES - 1;
    cfg.thread_name = "outer";
    cfg.inherit_cfg = true;
    cfg.stack_alloc_caps = 0;
    TEST_ASSERT_EQUAL(ESP_OK, esp_pthread_set_cfg(&cfg));
    TEST_ASSERT_EQUAL(0, pthread_create(&t, NULL, thread_looks, &s));
    pthread_join(t, NULL);
    TEST_ASSERT_EQUAL(7, s.priority);
    TEST_ASSERT_EQUAL(CONFIG_FREERTOS_NUMBER_OF_CORES - 1, s.core);
    TEST_ASSERT_EQUAL_STRING("outer", s.name);
    TEST_ASSERT_EQUAL(ESP_OK, s.inner_answer);
    TEST_ASSERT_NULL(s.inner.thread_name);
    TEST_ASSERT_TRUE(s.inner.inherit_cfg);
    TEST_ASSERT_EQUAL(7, s.inner.prio);
    TEST_ASSERT_EQUAL_HEX(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL, s.inner.stack_alloc_caps);
    TEST_ASSERT_EQUAL_STRING("outer", s.inner_name); // the running task's name
    cfg.inherit_cfg = false;
    cfg.prio = 200; // too high: the default instead
    TEST_ASSERT_EQUAL(ESP_OK, esp_pthread_set_cfg(&cfg));
    TEST_ASSERT_EQUAL(0, pthread_create(&t, NULL, thread_looks, &s));
    pthread_join(t, NULL);
    TEST_ASSERT_EQUAL(CONFIG_PTHREAD_TASK_PRIO_DEFAULT, s.priority);
    TEST_ASSERT_EQUAL(ESP_ERR_NOT_FOUND, s.inner_answer);
    memset(&none, 0, sizeof(none));
    TEST_ASSERT_EQUAL_MEMORY(&none, &s.inner, sizeof(none));
    cfg = esp_pthread_get_default_config();
    esp_pthread_set_cfg(&cfg);
}

TEST_CASE("mutex and attribute errors", "[more]")
{
    pthread_mutexattr_t a;
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER, zero = 0;
    pthread_attr_t t;
    int n = -1;
    size_t bytes = 0;
    memset(&a, 0xff, sizeof(a));
    TEST_ASSERT_EQUAL(0, pthread_mutexattr_init(&a));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_settype(&a, 3));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_settype(&a, -1));
    TEST_ASSERT_EQUAL(0, pthread_mutexattr_destroy(&a));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_init(&m, &a));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_init(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_destroy(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_gettype(NULL, &n));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutexattr_settype(NULL, 0));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_init(NULL, NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_lock(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_lock(&zero));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_trylock(&zero));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_unlock(&zero));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_unlock(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_destroy(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_mutex_destroy(&zero));
    m = PTHREAD_MUTEX_INITIALIZER;
    TEST_ASSERT_EQUAL(0, pthread_mutex_destroy(&m));
    TEST_ASSERT_EQUAL(0, pthread_mutex_trylock(&m));
    TEST_ASSERT_EQUAL(EBUSY, pthread_mutex_destroy(&m));
    TEST_ASSERT_EQUAL(0, pthread_mutex_unlock(&m));
    TEST_ASSERT_EQUAL(0, pthread_mutex_destroy(&m));
    memset(&t, 0xff, sizeof(t));
    TEST_ASSERT_EQUAL(0, pthread_attr_init(&t));
    TEST_ASSERT_EQUAL(0, t.is_initialized | t.contentionscope | t.schedpolicy | (int)t.stackaddr);
    TEST_ASSERT_EQUAL(0, pthread_attr_getdetachstate(&t, &n));
    TEST_ASSERT_EQUAL(PTHREAD_CREATE_JOINABLE, n);
    TEST_ASSERT_EQUAL(0, pthread_attr_setdetachstate(&t, PTHREAD_CREATE_DETACHED));
    TEST_ASSERT_EQUAL(0, pthread_attr_getdetachstate(&t, &n));
    TEST_ASSERT_EQUAL(PTHREAD_CREATE_DETACHED, n);
    TEST_ASSERT_EQUAL(EINVAL, pthread_attr_setdetachstate(&t, 2));
    TEST_ASSERT_EQUAL(0, pthread_attr_setstacksize(&t, 4321));
    TEST_ASSERT_EQUAL(0, pthread_attr_getstacksize(&t, &bytes));
    TEST_ASSERT_EQUAL(4321, bytes);
    TEST_ASSERT_EQUAL(0, pthread_attr_destroy(&t));
    TEST_ASSERT_EQUAL(0, pthread_attr_getstacksize(&t, &bytes));
    TEST_ASSERT_EQUAL(CONFIG_PTHREAD_TASK_STACK_SIZE_DEFAULT, bytes);
    TEST_ASSERT_EQUAL(EINVAL, pthread_attr_init(NULL));
    TEST_ASSERT_EQUAL(EINVAL, pthread_attr_getstacksize(NULL, &bytes));
    TEST_ASSERT_EQUAL(EINVAL, pthread_attr_getdetachstate(NULL, &n));
    TEST_ASSERT_EQUAL(ENOENT, pthread_setspecific(999, &n));
    TEST_ASSERT_EQUAL(0, pthread_key_delete(999));
}

ssize_t _write_r_console(struct _reent *, int, const void *, size_t);
ssize_t _read_r_console(struct _reent *, int, void *, size_t);

// ---- newlib's locks ----

TEST_CASE("older locks: made on first use, or by their init", "[more]")
{
    _lock_t l = 0, r = 0;
    TEST_ASSERT_EQUAL(0, _lock_try_acquire(&l));
    TEST_ASSERT_NOT_EQUAL(0, l);
    TEST_ASSERT_EQUAL(-1, _lock_try_acquire(&l));
    _lock_release(&l);
    _lock_acquire(&l);
    _lock_release(&l);
    _lock_close(&l);
    TEST_ASSERT_EQUAL(0, l);
    _lock_close(&l);
    TEST_ASSERT_EQUAL(0, _lock_try_acquire_recursive(&r));
    _lock_acquire_recursive(&r);
    _lock_release_recursive(&r);
    _lock_release_recursive(&r);
    _lock_close_recursive(&r);
    TEST_ASSERT_EQUAL(0, r);
    l = r = (_lock_t)0x55;
    _lock_init(&l);
    _lock_init_recursive(&r);
    TEST_ASSERT_EQUAL(0, _lock_try_acquire(&l));
    TEST_ASSERT_EQUAL(-1, _lock_try_acquire(&l));
    _lock_release(&l);
    TEST_ASSERT_EQUAL(0, _lock_try_acquire_recursive(&r));
    TEST_ASSERT_EQUAL(0, _lock_try_acquire_recursive(&r));
    _lock_release_recursive(&r);
    _lock_release_recursive(&r);
    _lock_close(&l);
    _lock_close_recursive(&r);
}

extern StaticSemaphore_t __lock___sinit_recursive_mutex, __lock___malloc_recursive_mutex, __lock___env_recursive_mutex, __lock___sfp_recursive_mutex,
       __lock___atexit_recursive_mutex, __lock___at_quick_exit_mutex, __lock___tz_mutex, __lock___dd_hash_mutex, __lock___arc4random_mutex;
extern _lock_t __sfp_lock, __sinit_lock, __env_lock_object, __tz_lock_object;

TEST_CASE("newlib's nine locks are two, and the ROM has them", "[more]")
{
    TEST_ASSERT_EQUAL_PTR(&__lock___sinit_recursive_mutex, &__lock___malloc_recursive_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___sinit_recursive_mutex, &__lock___env_recursive_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___sinit_recursive_mutex, &__lock___sfp_recursive_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___sinit_recursive_mutex, &__lock___atexit_recursive_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___tz_mutex, &__lock___at_quick_exit_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___tz_mutex, &__lock___dd_hash_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___tz_mutex, &__lock___arc4random_mutex);
    TEST_ASSERT_EQUAL_PTR(&__lock___sfp_recursive_mutex, __sfp_lock);
    TEST_ASSERT_EQUAL_PTR(&__lock___sfp_recursive_mutex, __sinit_lock);
    TEST_ASSERT_EQUAL_PTR(&__lock___sfp_recursive_mutex, __env_lock_object);
    TEST_ASSERT_EQUAL_PTR(&__lock___tz_mutex, __tz_lock_object);
}

static _lock_t s_isr_lock;
static volatile int s_isr[4];
static bool IRAM_ATTR lock_isr(gptimer_handle_t t, const gptimer_alarm_event_data_t *e, void *arg)
{
    int i = s_isr[3];
    if (i < 2) {
        s_isr[i] = _lock_try_acquire(&s_isr_lock);
        if (s_isr[i] == 0) {
            _lock_release(&s_isr_lock);
        }
        s_isr[3] = i + 1;
    }
    return false;
}

TEST_CASE("a lock tried in an interrupt, free and taken", "[more]")
{
    gptimer_handle_t t;
    gptimer_config_t c = {.clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000};
    gptimer_alarm_config_t a = {.alarm_count = 5000, .flags.auto_reload_on_alarm = true};
    gptimer_event_callbacks_t cb = {.on_alarm = lock_isr};
    s_isr[0] = s_isr[1] = 9;
    s_isr[3] = 0;
    _lock_init(&s_isr_lock);
    TEST_ESP_OK(gptimer_new_timer(&c, &t));
    TEST_ESP_OK(gptimer_register_event_callbacks(t, &cb, NULL));
    TEST_ESP_OK(gptimer_set_alarm_action(t, &a));
    TEST_ESP_OK(gptimer_enable(t));
    TEST_ESP_OK(gptimer_start(t));
    while (s_isr[3] == 0) { }
    _lock_acquire(&s_isr_lock);
    while (s_isr[3] == 1) { }
    _lock_release(&s_isr_lock);
    TEST_ESP_OK(gptimer_stop(t));
    TEST_ESP_OK(gptimer_disable(t));
    TEST_ESP_OK(gptimer_del_timer(t));
    TEST_ASSERT_EQUAL(0, s_isr[0]);
    TEST_ASSERT_EQUAL(-1, s_isr[1]);
    TEST_ASSERT_EQUAL(0, _lock_try_acquire(&s_isr_lock));
    _lock_release(&s_isr_lock);
    _lock_close(&s_isr_lock);
}

// ---- the heap ----

void *valloc(size_t); void *pvalloc(size_t); void cfree(void *);

TEST_CASE("every way to allocate", "[more]")
{
    char *p = malloc(100);
    memset(p, 0xa5, 100);
    p = realloc(p, 200);
    TEST_ASSERT_EQUAL_HEX8(0xa5, p[99]);
    free(p);
    for (int i = 0; i < 20; i++) {
        p = malloc(300);
        memset(p, 0xff, 300);
        free(p);
        p = i & 1 ? calloc(3, 97) : _calloc_r(_REENT, 97, 3);
        for (int k = 0; k < 291; k++) {
            TEST_ASSERT_EQUAL_HEX8(0, p[k]);
        }
        i & 1 ? _free_r(_REENT, p) : cfree(p);
    }
    TEST_ASSERT_NULL(calloc(0x10000, 0x10001));
    TEST_ASSERT_NULL(calloc(0x10000, 0x10000));
    TEST_ASSERT_NULL(calloc(0x1000, 0x1000));
    TEST_ASSERT_NULL(malloc(0x7fffffff));
    p = _realloc_r(_REENT, _malloc_r(_REENT, 8), 64);
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_NULL(realloc(p, 0));
    void *q[4] = {memalign(64, 10), aligned_alloc(128, 256), valloc(20), pvalloc(20)};
    TEST_ASSERT_EQUAL(0, (int)q[0] & 63);
    TEST_ASSERT_EQUAL(0, (int)q[1] & 127);
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_NOT_NULL(q[i]);
        free(q[i]);
    }
    struct mallinfo m, zero = {0};
    memset(&m, 0xff, sizeof(m));
    m = mallinfo();
    TEST_ASSERT_EQUAL_MEMORY(&zero, &m, sizeof(m));
    TEST_ASSERT_EQUAL(0, malloc_trim(1) | mallopt(1, 1) | malloc_usable_size(p));
    malloc_stats();
}

static IRAM_ATTR __attribute__((noinline)) int heap_and_locks_without_flash(_lock_t *l, uint64_t *n)
{
    spi_flash_disable_interrupts_caches_and_other_cpu();
    int ok = 0;
    char *p = malloc(40);
    ok += p != 0;
    p = realloc(p, 80);
    ok += p != 0;
    free(p);
    p = calloc(4, 10);
    ok += p != 0 && p[39] == 0;
    free(p);
    ok += _lock_try_acquire(l) == 0;
    _lock_release(l);
    ok += __atomic_add_fetch_8(n, 0x100000001ULL, 5) == 0x200000000ULL;
    spi_flash_enable_interrupts_caches_and_other_cpu();
    return ok;
}

TEST_CASE("heap, locks and atomics with the flash cache off", "[more]")
{
    _lock_t l;
    uint64_t n = 0xffffffff;
    _lock_init(&l);
    TEST_ASSERT_EQUAL(5, heap_and_locks_without_flash(&l, &n));
    _lock_close(&l);
}

// ---- 8-byte atomics ----

unsigned long long __sync_fetch_and_nand_8(volatile void *, unsigned long long);
unsigned long long __sync_nand_and_fetch_8(volatile void *, unsigned long long);

TEST_CASE("atomics on 8 bytes, by both families of names, and on any size", "[more]")
{
    const uint64_t A = 0x0123456789abcdefULL, B = 0xfedcba9800000001ULL;
    volatile uint64_t v;
    uint64_t e, d;
#define OP(name, expr) \
    v = A; TEST_ASSERT_TRUE(__atomic_fetch_##name##_8(&v, B, 5) == A && v == (expr)); \
    v = A; TEST_ASSERT_TRUE(__atomic_##name##_fetch_8(&v, B, 5) == (expr) && v == (expr)); \
    v = A; TEST_ASSERT_TRUE(__sync_fetch_and_##name##_8(&v, B) == A && v == (expr)); \
    v = A; TEST_ASSERT_TRUE(__sync_##name##_and_fetch_8(&v, B) == (expr) && v == (expr));
    OP(add, A + B) OP(sub, A - B) OP(and, A & B) OP(or, A | B) OP(xor, A ^ B) OP(nand, ~(A & B))
    v = A; TEST_ASSERT_TRUE(__atomic_exchange_8(&v, B, 5) == A && v == B);
    __atomic_store_8(&v, A, 5); TEST_ASSERT_TRUE(__atomic_load_8(&v, 5) == A);
    e = A; TEST_ASSERT_TRUE(__atomic_compare_exchange_8(&v, &e, B, 0, 5, 5) && v == B && e == A);
    e = B ^ (1ULL << 40); TEST_ASSERT_TRUE(!__atomic_compare_exchange_8(&v, &e, A, 0, 5, 5) && v == B && e == B);
    TEST_ASSERT_TRUE(!__sync_bool_compare_and_swap_8(&v, A, 5) && v == B);
    TEST_ASSERT_TRUE(__sync_bool_compare_and_swap_8(&v, B, A) && v == A);
    TEST_ASSERT_TRUE(__sync_val_compare_and_swap_8(&v, B, 5) == A && v == A);
    TEST_ASSERT_TRUE(__sync_val_compare_and_swap_8(&v, A, B) == A && v == B);
    TEST_ASSERT_TRUE(__sync_lock_test_and_set_8(&v, A) == B && v == A);
    // By its symbol: gcc 14.2 writes no call for __sync_lock_release_8, and no store either.
    extern void release_8(volatile void *) __asm__("__sync_lock_release_8");
    release_8(&v); TEST_ASSERT_TRUE(v == 0);

    extern void any_load(size_t, const volatile void *, void *, int) __asm__("__atomic_load");
    extern void any_store(size_t, volatile void *, void *, int) __asm__("__atomic_store");
    extern bool any_exchange(size_t, volatile void *, void *, void *, int, int) __asm__("__atomic_compare_exchange");
    char x[13] = "abcdefghijkl", y[13] = "............", z[13] = "ABCDEFGHIJKL";
    any_load(12, x, y, 5); TEST_ASSERT_EQUAL_STRING(x, y);
    any_store(11, y, z, 5); TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKl", y);
    TEST_ASSERT_FALSE(any_exchange(12, x, z, y, 5, 5)); TEST_ASSERT_EQUAL_STRING("abcdefghijkl", z);
    TEST_ASSERT_TRUE(any_exchange(12, x, z, y, 5, 5)); TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKl", x);
    (void)d;
}

// ---- the clock ----

TEST_CASE("clock errors, resolution, times and settime", "[more]")
{
    struct timespec t = {.tv_sec = 1700000000, .tv_nsec = 123456789}, u;
    struct timeval v;
    struct tms m;
    errno = 0; TEST_ASSERT_EQUAL(-1, clock_gettime(CLOCK_REALTIME, NULL)); TEST_ASSERT_EQUAL(EINVAL, errno);
    errno = 0; TEST_ASSERT_EQUAL(-1, clock_gettime(77, &u)); TEST_ASSERT_EQUAL(EINVAL, errno);
    errno = 0; TEST_ASSERT_EQUAL(-1, clock_settime(CLOCK_MONOTONIC, &t)); TEST_ASSERT_EQUAL(EINVAL, errno);
    errno = 0; TEST_ASSERT_EQUAL(-1, clock_settime(CLOCK_REALTIME, NULL)); TEST_ASSERT_EQUAL(EINVAL, errno);
    errno = 0; TEST_ASSERT_EQUAL(-1, clock_getres(CLOCK_REALTIME, NULL)); TEST_ASSERT_EQUAL(EINVAL, errno);
    TEST_ASSERT_EQUAL(0, clock_getres(CLOCK_MONOTONIC, &u)); TEST_ASSERT_EQUAL(0, u.tv_sec); TEST_ASSERT_EQUAL(1000, u.tv_nsec);
    TEST_ASSERT_EQUAL(0, clock_settime(CLOCK_REALTIME, &t));
    TEST_ASSERT_EQUAL(0, clock_gettime(CLOCK_REALTIME, &u));
    TEST_ASSERT_EQUAL(1700000000, (int)u.tv_sec); TEST_ASSERT_INT_WITHIN(500000, 123456000 + 250000, u.tv_nsec);
    TEST_ASSERT_EQUAL(0, u.tv_nsec % 1000);
    TEST_ASSERT_EQUAL(0, gettimeofday(NULL, NULL));
    TEST_ASSERT_EQUAL(0, settimeofday(NULL, NULL));
    TickType_t ticks = xTaskGetTickCount();
    memset(&m, 0xff, sizeof(m));
    clock_t c = times(&m);
    gettimeofday(&v, NULL);
    TEST_ASSERT_INT_WITHIN(1, (int)v.tv_sec, c);
    TEST_ASSERT_INT_WITHIN(2, ticks * portTICK_PERIOD_MS, m.tms_stime);
    TEST_ASSERT_EQUAL(0, m.tms_utime | m.tms_cutime | m.tms_cstime);
    TEST_ASSERT_EQUAL(0, clock_gettime(CLOCK_MONOTONIC, &u));
    TEST_ASSERT_INT_WITHIN(200000, (int)esp_timer_get_time(), (int)(u.tv_sec * 1000000LL + u.tv_nsec / 1000));
}

TEST_CASE("adjtime: limits, what is left, both ways, and settimeofday ends it", "[more]")
{
    struct timeval d = {.tv_sec = 2147}, left = {9, 9}, before, after;
    settimeofday(&(struct timeval) {.tv_sec = 1700000000}, NULL);
    errno = 0; TEST_ASSERT_EQUAL(-1, adjtime(&d, NULL)); TEST_ASSERT_EQUAL(EINVAL, errno);
    d.tv_sec = -2147; TEST_ASSERT_EQUAL(-1, adjtime(&d, NULL));
    TEST_ASSERT_EQUAL(0, adjtime(NULL, &left)); TEST_ASSERT_EQUAL(0, (int)left.tv_sec); TEST_ASSERT_EQUAL(0, left.tv_usec);
    for (int sign = -1; sign < 2; sign += 2) {
        d.tv_sec = 3 * sign; d.tv_usec = 200000 * sign;
        TEST_ASSERT_EQUAL(0, adjtime(&d, NULL));
        gettimeofday(&before, NULL);
        int64_t from = esp_timer_get_time();
        while (esp_timer_get_time() - from < 640000) {
            gettimeofday(&after, NULL);
            vTaskDelay(7);
        }
        gettimeofday(&after, NULL);
        int64_t real = esp_timer_get_time() - from, seen = (after.tv_sec - before.tv_sec) * 1000000LL + after.tv_usec - before.tv_usec;
        TEST_ASSERT_INT_WITHIN(400, (int)(real / 64) * sign, (int)(seen - real));
        TEST_ASSERT_EQUAL(0, adjtime(NULL, &left));
        TEST_ASSERT_INT_WITHIN(400, 3200000 - (int)(real / 64), sign * (int)(left.tv_sec * 1000000 + left.tv_usec));
        TEST_ASSERT_TRUE(left.tv_usec * sign > 0);
    }
    d.tv_sec = 0; d.tv_usec = 100; // done within 6.4 ms
    TEST_ASSERT_EQUAL(0, adjtime(&d, NULL));
    vTaskDelay(20);
    TEST_ASSERT_EQUAL(0, adjtime(NULL, &left)); TEST_ASSERT_EQUAL(0, left.tv_usec);
    d.tv_sec = 5; adjtime(&d, NULL);
    settimeofday(&after, NULL);
    TEST_ASSERT_EQUAL(0, adjtime(NULL, &left)); TEST_ASSERT_EQUAL(0, (int)left.tv_sec);
}

TEST_CASE("usleep and sleep never end early", "[more]")
{
    static const int us[] = {0, 1, 500, 999, 1000, 1001, 1999, 2000, 2500, 9999, 20001};
    for (int i = 0; i < sizeof(us) / sizeof(us[0]); i++) {
        vTaskDelay(1);
        int64_t from = esp_timer_get_time();
        TEST_ASSERT_EQUAL(0, usleep(us[i]));
        int took = esp_timer_get_time() - from;
        TEST_ASSERT_GREATER_OR_EQUAL(us[i], took);
        TEST_ASSERT_LESS_THAN(us[i] + 2200, took);
    }
    int64_t from = esp_timer_get_time();
    TEST_ASSERT_EQUAL(0, sleep(1));
    TEST_ASSERT_INT_WITHIN(1500, 1001000, (int)(esp_timer_get_time() - from));
}

// ---- system calls ----

#define REFUSES(code, call) do { errno = 0; TEST_ASSERT_EQUAL(-1, (int)(call)); TEST_ASSERT_EQUAL(code, errno); } while (0)

TEST_CASE("system calls nothing replaces", "[more]")
{
    REFUSES(ENOSYS, system("ls"));
    REFUSES(ENOSYS, _system_r(_REENT, "ls"));
    REFUSES(ENOSYS, _getpid_r(_REENT));
    REFUSES(ENOSYS, _kill_r(_REENT, 1, 2));
    REFUSES(ENOSYS, _isatty_r(_REENT, 1));
    TEST_ASSERT_EQUAL(3, _write_r_console(_REENT, 2, "ab\n", 3));
    REFUSES(EBADF, _write_r_console(_REENT, 0, "x", 1));
#if CONFIG_VFS_SUPPORT_IO
    TEST_ASSERT_EQUAL(O_RDWR, fcntl(1, F_GETFL, 0) & O_ACCMODE); // the VFS component's answer
    REFUSES(EBADF, fcntl(50, F_GETFL, 0));
#endif
}

int __real_esp_rom_output_tx_one_char(uint8_t c);
int __real_esp_rom_output_rx_one_char(uint8_t *c);
static volatile bool s_caught;
static char s_sent[16];
static const char *s_typed;
static volatile int s_sent_count, s_typed_count;

int __wrap_esp_rom_output_tx_one_char(uint8_t c)
{
    if (!s_caught) {
        return __real_esp_rom_output_tx_one_char(c);
    }
    s_sent[s_sent_count++ & 15] = c;
    return 0;
}

int __wrap_esp_rom_output_rx_one_char(uint8_t *c)
{
    if (!s_caught) {
        return __real_esp_rom_output_rx_one_char(c);
    }
    if (s_typed_count == 0) {
        return 1;
    }
    s_typed_count--;
    *c = *s_typed++;
    return 0;
}

TEST_CASE("system calls: every byte of the console, both ways", "[more]")
{
    static const char out[] = "a\0\n\xff\x80z";
    char in[8] = "........";
    memset(s_sent, '.', sizeof(s_sent));
    s_sent_count = 0;
    s_typed = "q\xff\nrs";
    s_typed_count = 5;
    fflush(stdout);
    s_caught = true;
    int wrote = _write_r_console(_REENT, 1, out, 6);
    int first = _read_r_console(_REENT, 0, in, 2);  // as many as asked for
    int second = _read_r_console(_REENT, 0, in + 2, 6); // as many as there are
    errno = 0;
    int third = _read_r_console(_REENT, 0, in, 6);
    int code = errno;
    s_caught = false;
    TEST_ASSERT_EQUAL(6, wrote);
    TEST_ASSERT_EQUAL(6, s_sent_count);
    TEST_ASSERT_EQUAL_MEMORY("a\0\n\xff\x80z..........", s_sent, 16);
    TEST_ASSERT_EQUAL(2, first);
    TEST_ASSERT_EQUAL(3, second);
    TEST_ASSERT_EQUAL_MEMORY("q\xff\nrs...", in, 8);
    TEST_ASSERT_EQUAL(-1, third);
    TEST_ASSERT_EQUAL(EWOULDBLOCK, code);
}

#if !CONFIG_VFS_SUPPORT_IO
TEST_CASE("system calls without the VFS component", "[more]")
{
    struct stat st, want = {.st_mode = S_IFCHR};
    char b[8];
    TEST_ASSERT_EQUAL(6, write(1, "hello\n", 6));
    TEST_ASSERT_EQUAL(0, write(1, "", 0));
    REFUSES(EBADF, write(0, "x", 1));
    REFUSES(EBADF, write(3, "x", 1));
    REFUSES(EWOULDBLOCK, read(0, b, sizeof(b)));
    REFUSES(EWOULDBLOCK, _read_r_console(_REENT, 0, b, 0));
    REFUSES(EBADF, read(1, b, 1));
    for (int fd = 1; fd < 3; fd++) {
        memset(&st, 0xff, sizeof(st));
        TEST_ASSERT_EQUAL(0, fstat(fd, &st));
        TEST_ASSERT_EQUAL_MEMORY(&want, &st, sizeof(st));
        TEST_ASSERT_EQUAL(0, fsync(fd));
    }
    REFUSES(EBADF, fstat(0, &st));
    REFUSES(EBADF, fsync(0));
    REFUSES(ENOSYS, open("/x", O_RDONLY));
    REFUSES(ENOSYS, close(1));
    REFUSES(ENOSYS, lseek(1, 0, SEEK_SET));
    REFUSES(ENOSYS, stat("/x", &st));
    REFUSES(ENOSYS, link("/x", "/y"));
    REFUSES(ENOSYS, unlink("/x"));
    REFUSES(ENOSYS, _rename_r(_REENT, "/x", "/y"));
    REFUSES(ENOSYS, fcntl(1, F_GETFL));
    REFUSES(ENOSYS, fcntl(1, F_SETFL, O_NONBLOCK));
}
#endif
