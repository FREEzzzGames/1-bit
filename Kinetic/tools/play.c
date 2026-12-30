#include "machine.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    uint8_t *frame=kinetic_begin(), reference[32400];
    int32_t event[5], expected[512];
    FILE *f=fopen("build/trace.bin","rb");
    assert(f && frame);
    int n=0;
    while (fread(event,4,5,f)==5) {
        assert(fread(expected,4,512,f)==512);
        assert(fread(reference,1,32400,f)==32400);
        int32_t actual=kinetic_frame(event[0],event[1],event[2],event[3]);
        assert(actual==event[4]);
        for(unsigned j=0;j<512;j++) assert(kinetic_state(j)==expected[j]);
        assert(memcmp(frame,reference,32400)==0);
        n++;
    }
    assert(n==964 && feof(f));
    fclose(f);
    printf("%d frames, states and click events match in Wasm and native C.\n", n);
}
