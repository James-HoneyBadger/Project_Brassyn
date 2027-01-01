"""Brassyn III RTC periodic interrupt semantics and device diagnostics."""
from pathlib import Path
p=Path('misc.c');s=p.read_text()
a=s.index('static void cmos_update_timer(CMOS *s)')
b=s.index('uint8_t cmos_ioport_read',a)
s=s[:a]+'''static void cmos_irq_level(CMOS *s)
{
    int asserted = (s->data[RTC_REG_C] & 0x40) && (s->data[RTC_REG_B] & REG_B_PIE);
    if(asserted) s->data[RTC_REG_C] |= 0x80;
    else s->data[RTC_REG_C] &= ~0x80;
    s->set_irq(s->pic,s->irq,asserted);
}
static void cmos_update_timer(CMOS *s)
{
    int period_code=s->data[RTC_REG_A]&0x0f;
    s->irq_period=0;
    if(period_code && (s->data[RTC_REG_A]&0x70)==0x20) {
        if(period_code<=2) period_code+=7;
        s->irq_period=1u<<(period_code-1);
        s->irq_timeout=(cmos_get_timer(s)+s->irq_period)&~(s->irq_period-1);
    }
    cmos_irq_level(s);
}
void cmos_update_irq(CMOS *s)
{
    if(!s->irq_period)return;
    uint32_t now=cmos_get_timer(s);
    if((int32_t)(now-s->irq_timeout)>=0) {
        s->irq_timeout=(now+s->irq_period)&~(s->irq_period-1);
        s->data[RTC_REG_C]|=0x40;
        cmos_irq_level(s);
    }
}
''' + s[b:]
s=s.replace('uint8_t val = cmos->data[cmos->index];\n\treturn val;', '''uint8_t val = cmos->data[cmos->index];
    if(cmos->index==RTC_REG_C) {
        cmos->data[RTC_REG_C]=0;
        cmos_irq_level(cmos);
    }
    return val;''')
s=s.replace('case RTC_REG_B:\n\t\t\ts->data[s->index] = val;', 'case RTC_REG_C: case RTC_REG_D: break;\n\t\tcase RTC_REG_B:\n\t\t\ts->data[s->index] = val;')
# Start periodic oscillator at reset, even when interrupts are masked.
s=s.replace('CMOS *cmos_init(', 'static void cmos_update_timer(CMOS *s);\nCMOS *cmos_init(',1)
s=s.replace('c->data[13] = 0x80;','c->data[13] = 0x80;\n\tcmos_update_timer(c);',1)
s+='''\nvoid hb_rtc_trace(CMOS *s) { fprintf(stderr,"P9 RTC a=%02x b=%02x c=%02x period=%u\\n",s->data[10],s->data[11],s->data[12],s->irq_period); }\n'''
p.write_text(s)
p=Path('i8259.c');s=p.read_text()
s=s.replace('PicState pics[2];','PicState pics[2];\n    unsigned hb_ack[16];')
s=s.replace('pic_update_irq(s);\n\treturn intno;', 's->hb_ack[irq]++;\n\tpic_update_irq(s);\n\treturn intno;',1)
s+='''\nvoid hb_pic_trace(PicState2 *s) {
 fprintf(stderr,"P9 PIC master=%02x/%02x/%02x slave=%02x/%02x/%02x ack pit=%u rtc=%u ide=%u spurious7=%u irq1=%u\\n",
 s->pics[0].irr,s->pics[0].imr,s->pics[0].isr,s->pics[1].irr,s->pics[1].imr,s->pics[1].isr,s->hb_ack[0],s->hb_ack[8],s->hb_ack[14],s->hb_ack[7],s->hb_ack[1]);
}\n'''
p.write_text(s)
p=Path('ide.c');s=p.read_text();s=s.replace('static void ide_exec_cmd(IDEState *s, int val)\n{','''static void ide_exec_cmd(IDEState *s, int val)
{
    if(val!=WIN_READ && val!=WIN_READ_ONCE && val!=WIN_MULTREAD)
        fprintf(stderr,"P9 ATA cmd=%02x feature=%02x count=%02x select=%02x\\n",val,s->feature,s->nsector,s->select);''',1);p.write_text(s)
