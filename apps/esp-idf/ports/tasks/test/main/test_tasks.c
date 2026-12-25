/* What IDF's own tests of FreeRTOS leave out of tasks.c: priorities lent for mutexes, time-outs and aborted waits with a
 * mutex, the states and reports of tasks, and priorities raised for a while. It prints what the kernel answers, which has
 * to be the same with gcc's tasks.c and with Blood's. Workers are pinned to core 0, below the task that tells them what to do. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "freertos/idf_additions.h"
#include "esp_private/freertos_debug.h"
#include "esp_private/freertos_idf_additions_priv.h"

typedef struct { TaskHandle_t task; SemaphoreHandle_t go; void (*volatile f)(void *); void *volatile arg; volatile int result; volatile int done; } worker_t;
static SemaphoreHandle_t s_a, s_b;
static EventGroupHandle_t s_bits;
static const char *const STATES[] = {"running", "ready", "blocked", "suspended", "deleted", "invalid"};

static void work(void *arg)
{
    worker_t *w = arg;
    for (;;) if (xSemaphoreTake(w->go, portMAX_DELAY)) { w->f(w->arg); w->done++; } /* not if a test aborted the wait */
}
static worker_t *worker(const char *name, int priority)
{
    worker_t *w = calloc(1, sizeof(worker_t));
    w->go = xSemaphoreCreateBinary();
    xTaskCreatePinnedToCore(work, name, 3072, w, priority, &w->task, 0);
    return w;
}
/* Lets the workers run until all of them wait. */
static void settle(void) { vTaskDelay(5); }
static void tell(worker_t *w, void (*f)(void *), void *arg) { w->f = f; w->arg = arg; xSemaphoreGive(w->go); settle(); }
static void end(worker_t *w) { vTaskDelete(w->task); vSemaphoreDelete(w->go); free(w); settle(); }

static int priority(worker_t *w) { return uxTaskPriorityGet(w->task); }
static int base(worker_t *w) { TaskStatus_t s; vTaskGetInfo(w->task, &s, pdFALSE, eInvalid); return s.uxBasePriority; }
static void show(const char *when, worker_t *w) { printf("  %-46s priority %d base %d %s\n", when, priority(w), base(w), STATES[eTaskGetState(w->task)]); }

static void take(void *m) { xSemaphoreTake(m, portMAX_DELAY); }
static void try(void *m) { xSemaphoreTake(m, 25); }
static void give(void *m) { xSemaphoreGive(m); }
static void spin(void *stop) { while (!*(volatile int *)stop) {} }

static void lending(void)
{
    printf("a mutex lends the holder a waiting task's priority\n");
    worker_t *low = worker("low", 3), *mid = worker("mid", 5), *high = worker("high", 8);
    tell(low, take, s_a); show("holds it", low);
    tell(mid, take, s_a); show("5 waits", low);
    tell(high, take, s_a); show("8 waits", low); show("the waiting one", high);
    vTaskPrioritySet(low->task, 4); show("its own priority set to 4", low);
    vTaskPrioritySet(low->task, 9); show("and to 9", low);
    vTaskPrioritySet(low->task, 2); show("and to 2", low);
    tell(low, give, s_a); show("gave it back", low); show("the next holder", high); show("still waiting", mid);
    tell(high, give, s_a); show("gave it on", mid); show("the one before", high);
    tell(mid, give, s_a); show("nobody waits", mid);
    printf("two mutexes, given back in either order\n");
    for (int order = 0; order < 2; order++) {
        tell(low, take, s_a); tell(low, take, s_b);
        tell(high, take, order ? s_b : s_a); show("8 waits for one", low);
        tell(low, give, s_a); show("gave the first", low); show("8", high);
        tell(low, give, s_b); show("gave the second", low); show("8", high);
        tell(high, give, order ? s_b : s_a);
    }
    end(low); end(mid); end(high);
}

static void giving_up(void)
{
    printf("a wait for a mutex that ends without it\n");
    worker_t *low = worker("low", 3), *mid = worker("mid", 5), *high = worker("high", 8);
    tell(low, take, s_a);
    tell(mid, take, s_a); tell(high, try, s_a); show("5 waits, 8 for 25 ticks", low);
    vTaskDelay(35); show("8 gave up", low); printf("  8 did %d jobs\n", high->done);
    printf("  aborting 5: %d, again: %d\n", xTaskAbortDelay(mid->task), xTaskAbortDelay(high->task)); settle();
    show("5 gave up too, and 8 waits for nothing", low);
    tell(high, try, s_a); show("8 waits again", low);
    xTaskAbortDelay(high->task); settle(); show("aborted", low); printf("  8 did %d jobs\n", high->done);
    tell(low, give, s_a); show("gave it", low);
    printf("the holder ready all the while, with a second mutex or without\n");
    for (int both = 0; both < 2; both++) {
        volatile int stop = 0;
        tell(low, take, s_a); if (both) tell(low, take, s_b);
        tell(low, spin, (void *)&stop); show("spins", low);
        tell(high, try, s_a); show("8 waits", low);
        vTaskDelay(35); show("8 gave up", low);
        stop = 1; settle(); if (both) tell(low, give, s_b); tell(low, give, s_a); show("gave all", low);
    }
    end(low); end(mid); end(high);
}

static void changed_waiter(int to)
{
    printf("a waiter whose own priority goes to %d while it waits, and gives up\n", to);
    volatile int stop = 0;
    worker_t *low = worker("low", 3), *high = worker("high", 8);
    tell(low, take, s_a); tell(low, spin, (void *)&stop);
    tell(high, try, s_a); show("8 waits", low);
    vTaskPrioritySet(high->task, to); show("its new priority", low);
    vTaskDelay(35); show("the time is over", low); show("the waiter", high);
    stop = 1; settle(); tell(low, give, s_a); show("gave it", low);
    end(low); end(high);
}

static void wait_bits(void *arg) { ((worker_t *)arg)->result = xEventGroupWaitBits(s_bits, 6, pdTRUE, pdTRUE, 50); }
static void wait_notice(void *arg) { uint32_t v = 0; int r = xTaskNotifyWaitIndexed(1, 1, 2, &v, portMAX_DELAY); ((worker_t *)arg)->result = r * 1000 + v; }
static void delay_for_ever(void *arg) { vTaskDelay(portMAX_DELAY); }
static void suspend_self(void *arg) { vTaskSuspend(NULL); }
static void states(void)
{
    printf("states\n");
    worker_t *w = worker("w", 5);
    settle(); show("waits for a semaphore without a limit", w);
    vTaskSuspend(w->task); show("suspended while it did", w); vTaskResume(w->task); settle(); show("resumed", w);
    tell(w, wait_notice, w); show("waits for a notification", w);
    vTaskSuspend(w->task); show("suspended while it did", w);
    vTaskResume(w->task); settle(); printf("  it got %d\n", w->result);
    tell(w, wait_notice, w); xTaskNotifyIndexed(w->task, 0, 7, eSetValueWithOverwrite); settle(); show("notified at another index", w);
    xTaskNotifyIndexed(w->task, 1, 0x33, eSetBits); settle(); printf("  it got %d, left %lu\n", w->result, ulTaskNotifyValueClearIndexed(w->task, 1, 0));
    tell(w, wait_bits, w); show("waits for two bits", w);
    xEventGroupSetBits(s_bits, 2); settle(); show("has one", w);
    xEventGroupSetBits(s_bits, 4); settle(); printf("  it got %x, left %x\n", w->result, (unsigned)xEventGroupGetBits(s_bits));
    tell(w, wait_bits, w); printf("  aborted: %d\n", xTaskAbortDelay(w->task)); settle(); printf("  it got %x\n", w->result);
    tell(w, delay_for_ever, NULL); show("sleeps", w); printf("  aborted: %d\n", xTaskAbortDelay(w->task)); settle(); show("after that", w);
    tell(w, suspend_self, NULL); show("suspended itself", w); vTaskResume(w->task); settle(); show("resumed", w);
    printf("  aborting a task that is ready: %d\n", xTaskAbortDelay(xTaskGetIdleTaskHandleForCore(0)));
    end(w);
}

static void notices(void)
{
    printf("notifications\n");
    TaskHandle_t me = xTaskGetCurrentTaskHandle();
    uint32_t old;
    static const eNotifyAction ACTIONS[] = {eSetBits, eIncrement, eSetValueWithOverwrite, eSetValueWithoutOverwrite, eNoAction, eSetValueWithoutOverwrite};
    for (int i = 0; i < 6; i++) { int r = xTaskNotifyAndQueryIndexed(me, 1, 0x10 + i, ACTIONS[i], &old); printf("  action %d: %d, was %lx\n", ACTIONS[i], r, old); }
    printf("  clear state %d then %d, value %lx then %lx\n", xTaskNotifyStateClearIndexed(me, 1), xTaskNotifyStateClearIndexed(me, 1),
           ulTaskNotifyValueClearIndexed(me, 1, 0xF), ulTaskNotifyValueClearIndexed(me, 1, 0));
    printf("  take one off %lu, all %lu, none %lu\n", ulTaskNotifyTakeIndexed(1, pdFALSE, 0), ulTaskNotifyTakeIndexed(1, pdTRUE, 0), ulTaskNotifyTakeIndexed(1, pdTRUE, 3));
    printf("  wait, nothing there: %d\n", xTaskNotifyWaitIndexed(1, 0, 0, &old, 3));
    BaseType_t woken = pdFALSE;
    portDISABLE_INTERRUPTS();
    int r = xTaskNotifyIndexedFromISR(me, 1, 5, eSetValueWithoutOverwrite, &woken), q = xTaskNotifyIndexedFromISR(me, 1, 6, eSetValueWithoutOverwrite, &woken);
    vTaskNotifyGiveIndexedFromISR(me, 1, &woken);
    portENABLE_INTERRUPTS();
    printf("  as from an interrupt: %d %d, woken %d, value %lu\n", r, q, woken, ulTaskNotifyTakeIndexed(1, pdTRUE, 0));
}

static void times(void)
{
    printf("time\n");
    TickType_t last = xTaskGetTickCount(), first = last;
    int late[4];
    for (int i = 0; i < 3; i++) late[i] = xTaskDelayUntil(&last, 4);
    vTaskDelay(10); late[3] = xTaskDelayUntil(&last, 4);
    printf("  delayed %d %d %d, too late %d, asked for %lu\n", late[0], late[1], late[2], late[3], last - first);
    TimeOut_t t; TickType_t left = 10;
    vTaskSetTimeOutState(&t);
    printf("  timed out %d", xTaskCheckForTimeOut(&t, &left)); vTaskDelay(4);
    printf(", after 4 %d", xTaskCheckForTimeOut(&t, &left)); printf(" with %s", left <= 6 && left >= 5 ? "6 left" : "other"); vTaskDelay(8);
    printf(", after 12 %d with %lu left\n", xTaskCheckForTimeOut(&t, &left), left);
    left = portMAX_DELAY; printf("  never %d\n", xTaskCheckForTimeOut(&t, &left));
    TickType_t before = xTaskGetTickCount();
    xTaskCatchUpTicks(20);
    printf("  caught up %s\n", xTaskGetTickCount() - before >= 20 && xTaskGetTickCount() - before <= 21 ? "20" : "other");
    vTaskSuspendAll(); vTaskSuspendAll();
    int state[3] = {xTaskGetSchedulerState()};
    xTaskResumeAll(); state[1] = xTaskGetSchedulerState(); xTaskResumeAll(); state[2] = xTaskGetSchedulerState();
    printf("  scheduler %d %d %d\n", state[0], state[1], state[2]);
}

static void raising(void)
{
    printf("priorities raised for a while\n");
    TaskHandle_t me = xTaskGetCurrentTaskHandle();
    prvTaskSavedPriority_t saved, inner;
    printf("  %d", uxTaskPriorityGet(me)); prvTaskPriorityRaise(&saved, 18); printf(" %d", uxTaskPriorityGet(me));
    prvTaskPriorityRaise(&inner, 12); printf(" %d", uxTaskPriorityGet(me)); prvTaskPriorityRestore(&inner); printf(" %d", uxTaskPriorityGet(me));
    xSemaphoreTake(s_a, 0); prvTaskPriorityRestore(&saved); printf(" %d", uxTaskPriorityGet(me)); xSemaphoreGive(s_a); printf(" %d\n", uxTaskPriorityGet(me));
}

static int by_name(const void *a, const void *b) { return strcmp(((const TaskStatus_t *)a)->pcTaskName, ((const TaskStatus_t *)b)->pcTaskName); }
static void reports(void)
{
    printf("reports\n");
    worker_t *w = worker("a name that is too long", 5);
    settle();
    static TaskStatus_t all[16];
    static TaskSnapshot_t snapshots[16];
    configRUN_TIME_COUNTER_TYPE total;
    printf("  no room: %d\n", (int)uxTaskGetSystemState(all, 1, &total));
    int n = uxTaskGetSystemState(all, 16, &total);
    qsort(all, n, sizeof(all[0]), by_name);
    for (int i = 0; i < n; i++) printf("  %-16s state %d priority %d base %d core %d stack %s\n", all[i].pcTaskName, all[i].eCurrentState, (int)all[i].uxCurrentPriority, (int)all[i].uxBasePriority,
                                       (int)xTaskGetCoreID(all[i].xHandle), all[i].pxStackBase == pxTaskGetStackStart(all[i].xHandle) && all[i].usStackHighWaterMark == uxTaskGetStackHighWaterMark(all[i].xHandle) ? "right" : "moved");
    UBaseType_t bytes;
    int m = uxTaskGetSnapshotAll(snapshots, 16, &bytes), found = 0;
    for (int i = 0; i < m; i++) for (int k = 0; k < n; k++) found += snapshots[i].pxTCB == all[k].xHandle && snapshots[i].pxTopOfStack >= all[k].pxStackBase && snapshots[i].pxTopOfStack < snapshots[i].pxEndOfStack;
    printf("  %d tasks, %d snapshots, %d of them right, control blocks of %d bytes\n", n, m, found, (int)bytes == sizeof(StaticTask_t));
    printf("  by name %d, not there %d\n", xTaskGetHandle("a name that is") == NULL, xTaskGetHandle("nobody") == NULL);
    printf("  cut name \"%s\" found %d\n", pcTaskGetName(w->task), xTaskGetHandle(pcTaskGetName(w->task)) == w->task);
    vTaskSetThreadLocalStoragePointer(w->task, 1, &total); vTaskSetThreadLocalStoragePointer(w->task, 99, &bytes);
    printf("  pointers %d %d %d\n", pvTaskGetThreadLocalStoragePointer(w->task, 1) == &total, pvTaskGetThreadLocalStoragePointer(w->task, 0) == NULL, pvTaskGetThreadLocalStoragePointer(w->task, 99) == NULL);
    vTaskSetTaskNumber(w->task, 42); printf("  number %d\n", (int)uxTaskGetTaskNumber(w->task));
#if CONFIG_FREERTOS_USE_STATS_FORMATTING_FUNCTIONS
    static char text[1024];
    vTaskList(text);
    int lines = 0, tabs = 0; for (char *p = text; *p; p++) { lines += *p == '\n'; tabs += *p == '\t'; }
    printf("  table of %d lines, %d tabs\n", lines, tabs);
    char *line = strstr(text, "a name"); if (line) { *strchr(line, '\r') = 0; printf("  [%.18s]\n", line); }
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
    vTaskGetRunTimeStats(text);
    int percent = 0; lines = 0; for (char *p = text; *p; p++) { lines += *p == '\n'; percent += *p == '%'; }
    printf("  times of %d tasks, %d shares, idle %s\n", lines, percent, ulTaskGetIdleRunTimeCounterForCore(0) > 0 && ulTaskGetIdleRunTimePercentForCore(0) <= 100 ? "counted" : "not counted");
#endif
#endif
    end(w);
}

void app_main(void)
{
    s_a = xSemaphoreCreateMutex(); s_b = xSemaphoreCreateMutex(); s_bits = xEventGroupCreate();
    vTaskPrioritySet(NULL, 15);
    printf("TRANSCRIPT\n");
    lending(); giving_up(); states(); notices(); times(); raising(); reports();
    changed_waiter(6);
    /* With CONFIG_FREERTOS_OPTIMIZED_SCHEDULER this is the end of C's: vTaskPriorityDisinheritAfterTimeout clears the bit of the
     * holder's new priority, where it should be the old one's. That one stays set over an empty list, and the next switch asserts. */
    changed_waiter(9);
    printf("TRANSCRIPT-END\n");
}
