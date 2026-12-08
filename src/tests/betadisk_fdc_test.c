/* GPL-3.0-or-later. Pruebas del contrato de puertos y pérdida de datos. */
#include "../storage/betadisk_fdc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char disk[655360];
static struct betadisk_fdc f;
static void out(unsigned port,unsigned value,uint64_t t)
{ betadisk_fdc_write(&f,port,value,t,disk,sizeof(disk)); }
static unsigned in(unsigned port,uint64_t t)
{ return betadisk_fdc_read(&f,port,t); }
int main(void)
{
    for (unsigned i=0;i<sizeof(disk);i++) disk[i]=(i/256+i)%251;
    betadisk_fdc_reset(&f);
    out(0xff,0x3c,0); /* Unidad A, cara cero. */
    out(0x7f,3,0);out(0x1f,0x18,0);
    assert(in(0x3f,0)==3 && (in(0x1f,0)&1));
    uint64_t t=f.busy_until;
    assert(!(in(0x1f,t)&1));
    out(0x5f,7,t);out(0x1f,0x80,t);
    assert((in(0xff,f.first_byte-1)&0x40)==0);
    uint64_t first=f.first_byte;
    size_t offset=(3*2*16+6)*256;
    for (unsigned i=0;i<256;i++) {
        assert(in(0xff,first+i*112)&0x40);
        assert(in(0x7f,first+i*112)==disk[offset+i]);
        assert(!(in(0xff,first+i*112)&0x40));
    }
    assert(!(in(0x1f,f.busy_until)&5));
    out(0xff,0x2c,f.busy_until); /* Cara uno. */
    t=f.busy_until;out(0x5f,7,t);out(0x1f,0x80,t);
    assert(in(0x7f,f.first_byte)==disk[offset+4096]);
    first=f.first_byte;
    assert(in(0x1f,first+3*112)&4);
    assert(in(0x7f,first+3*112)==disk[offset+4096+3]);
    out(0x1f,0xd8,first+4*112);assert(in(0xff,first+4*112)&0x80);
    assert(!(in(0xff,first+4*112)&0x40));
    out(0x1f,0xd0,first+5*112);assert(!(in(0xff,first+6*112)&0xc0));
    out(0x5f,0,0);out(0x1f,0x80,0);assert(in(0x1f,f.busy_until)&0x10);
    out(0x1f,0xc0,1000000);first=f.first_byte;
    assert(in(0x7f,first)==3);assert(in(0x7f,first+112)==1);
    assert(in(0x7f,first+345)==1);
    unsigned char before[256];memcpy(before,disk,256);
    out(0x1f,0xa0,2000000);assert(in(0x1f,2000000)&0x40);
    assert(!memcmp(before,disk,256));
    puts("Pentagon FDC: seek, sides, DRQ, data, lost data, address, abort and write rejection passed");
}
