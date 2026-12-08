/* GPL-3.0-or-later. Lectura MFM de sectores TRD, sin modificar el disco. */
#include "betadisk_fdc.h"
#include <string.h>

/* 300 rpm y 32 us/byte al ritmo de 3.5 MHz nominales del Pentagon. */
#define REV_T 700000ULL
#define BYTE_T 112ULL

void betadisk_fdc_reset(struct betadisk_fdc *f)
{
    memset(f,0,sizeof(*f));
    f->direction=1;
    f->type1=1;
}

static uint64_t next_slot(uint64_t now, unsigned slot)
{
    uint64_t start=now-now%REV_T+slot*REV_T/16;
    return start<now ? start+REV_T : start;
}

static void sync_transfer(struct betadisk_fdc *f, uint64_t now)
{
    if (f->length && now>=f->first_byte) {
        uint64_t expired=(now-f->first_byte)/BYTE_T;
        if (expired>(unsigned)f->length) expired=f->length;
        if (expired>(unsigned)f->position) {
            f->position=(int)expired;
            f->error|=4; /* Lost Data: el byte no espera al procesador. */
        }
    }
    if (f->irq_pending && now>=f->busy_until) { f->intrq=1; f->irq_pending=0; }
}

static int drq(const struct betadisk_fdc *f, uint64_t now)
{
    return f->position<f->length && now>=f->first_byte+f->position*BYTE_T;
}

uint8_t betadisk_fdc_read(struct betadisk_fdc *f, uint8_t port, uint64_t now)
{
    sync_transfer(f,now);
    switch (port) {
    case 0xff: return 0x3f | (f->intrq?0x80:0) | (drq(f,now)?0x40:0);
    case 0x1f: {
        uint8_t status=f->error | (now<f->busy_until?1:0);
        if (f->type1) {
            if (!f->cylinder) status|=4;
            if (now%REV_T<14000) status|=2;
        } else if (drq(f,now)) status|=2;
        f->intrq=0;
        return status;
    }
    case 0x3f: return f->track;
    case 0x5f: return f->sector;
    case 0x7f:
        if (drq(f,now)) f->data=f->buffer[f->position++];
        return f->data;
    default: return 255;
    }
}

void betadisk_fdc_write(struct betadisk_fdc *f, uint8_t port, uint8_t value,
                       uint64_t now, const uint8_t *disk, size_t size)
{
    switch (port) {
    case 0xff:
        if (!(value&4)) betadisk_fdc_reset(f);
        f->drive=value&3;
        f->side=(value&16)?0:1;
        return;
    case 0x3f: f->track=value; return;
    case 0x5f: f->sector=value; return;
    case 0x7f: f->data=value; return;
    case 0x1f: break;
    default: return;
    }
    unsigned hi=value>>4;
    f->command=value; f->position=f->length=0;
    f->error=0; f->intrq=0; f->irq_pending=1; f->busy_until=now;
    f->type1=hi<8;
    if (hi==13) { f->irq_pending=0; f->intrq=(value&8)!=0; return; }
    if (!disk || f->drive) { f->error=0x80; f->intrq=1; return; }
    if (hi<8) {
        int cylinder=f->cylinder;
        if (hi==0) { cylinder=0; f->track=0; }
        else if (hi==1) { cylinder=f->data; f->track=f->data; }
        else {
            if (hi==4 || hi==5) f->direction=1;
            if (hi==6 || hi==7) f->direction=-1;
            cylinder+=f->direction;
            if (cylinder<0) cylinder=0;
            if (value&16) f->track=(uint8_t)cylinder;
        }
        if (cylinder>83) cylinder=83;
        unsigned steps=cylinder>f->cylinder ? cylinder-f->cylinder : f->cylinder-cylinder;
        f->cylinder=(uint8_t)cylinder;
        f->busy_until=now+200+steps*21000ULL;
        return;
    }
    if (hi==8 || hi==9) {
        size_t offset=((size_t)f->cylinder*2+f->side)*4096+(f->sector-1)*256;
        if (f->sector<1 || f->sector>16 || f->track!=f->cylinder || offset+256>size) {
            f->error=0x10; f->busy_until=now+REV_T; return;
        }
        memcpy(f->buffer,disk+offset,256); f->length=256;
        f->first_byte=next_slot(now+1000,f->sector-1)+60*BYTE_T;
    } else if (hi==12) {
        unsigned slot=((now%REV_T)*16/REV_T+1)%16;
        f->buffer[0]=f->cylinder; f->buffer[1]=f->side;
        f->buffer[2]=(uint8_t)(slot+1); f->buffer[3]=1;
        f->buffer[4]=f->buffer[5]=0; /* CRC no consumido por los cargadores actuales. */
        f->sector=f->cylinder; f->length=6;
        f->first_byte=next_slot(now,slot)+20*BYTE_T;
    } else {
        /* No simular éxito en escrituras o comandos de pista no implementados. */
        f->error=0x40; f->intrq=1; return;
    }
    f->busy_until=f->first_byte+f->length*BYTE_T+2*BYTE_T;
}
