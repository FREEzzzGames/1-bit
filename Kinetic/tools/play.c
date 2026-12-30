#include "machine.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    uint8_t *frame=kinetic_begin();
    assert(frame);
    kinetic_frame(0,0,0,0);
    kinetic_frame(1,0,0,0);
    assert(kinetic_state(17)>2000);
    for(int i=0;i<60;i++) kinetic_frame(2,0,0,0);
    assert(kinetic_state(17)==0);
    puts("AOT input / spin / brake: OK");
}
