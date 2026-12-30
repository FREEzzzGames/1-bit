// Fixed memory adapter for a single freestanding wasm2c module.
// No allocator, interpreter, threads or dynamic linking.
#include "machine.h"
#include "flux.h"

static _Alignas(16) uint8_t arena[65536];
static w2c_flux app;
static wasm_rt_funcref_t functions[16];
WASM_RT_THREAD_LOCAL uint32_t wasm_rt_call_stack_depth;
bool wasm_rt_is_initialized(void) { return true; }
void wasm_rt_trap(wasm_rt_trap_t why) { (void)why; abort(); }
void wasm_rt_allocate_memory(wasm_rt_memory_t *m, uint64_t initial, uint64_t limit,
                             bool wide, uint32_t page_size) {
    if (initial != 1 || limit != 1 || wide || page_size != sizeof arena) abort();
    m->data=arena;
    m->data_end=arena+sizeof arena;
    m->size=sizeof arena;
    m->page_size=page_size;
    m->pages=m->max_pages=1;
    m->is64=false;
}
void wasm_rt_free_memory(wasm_rt_memory_t *m) { (void)m; }
uint64_t wasm_rt_grow_memory(wasm_rt_memory_t *m, uint64_t extra) {
    return extra ? UINT64_MAX : m->pages;
}
void wasm_rt_allocate_funcref_table(wasm_rt_funcref_table_t *t, uint32_t n, uint32_t max) {
    if (n>sizeof functions/sizeof functions[0]) abort();
    t->data=functions;
    t->size=n;
    t->max_size=max;
}
void wasm_rt_free_funcref_table(wasm_rt_funcref_table_t *t) { (void)t; }
uint8_t *kinetic_begin(void) {
    wasm2c_flux_instantiate(&app);
    w2c_flux_0x5F_wasm_call_ctors(&app);
    return arena+32768;
}
int32_t kinetic_frame(int32_t keys, int32_t x, int32_t y, int32_t twist) {
    return (int32_t)w2c_flux_frame(&app,30720,512,32768,32400,keys,x,y,twist);
}
int32_t kinetic_state(unsigned index) {
    int32_t out=0;
    if(index<512) memcpy(&out,arena+30720+index*4,4);
    return out;
}
