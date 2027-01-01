"""Deliver nested x86 exceptions, with bounded fault diagnostics."""
from pathlib import Path
p=Path('i386.c')
s=p.read_text()
old='''		TRY1(call_isr(cpu, cpu->excno, pusherr, 1));'''
new='''		// Keep the last 24 kernel exceptions and print the first 12.
		struct HBTrace {uword ip,sp,err,cr2,cr3;int ex;};
		static struct HBTrace history[24];
		static unsigned total;
		if(cpu->ip>=0x80000000u) {
			unsigned n=total++;
			history[n%24]=(struct HBTrace){cpu->ip,lreg32(4),cpu->excerr,cpu->cr2,cpu->cr3,cpu->excno};
			if(n<12) dolog("HB NT trace %u ex=%d err=%08x ip=%08x sp=%08x cr2=%08x cr3=%08x\\n",n,cpu->excno,cpu->excerr,cpu->ip,lreg32(4),cpu->cr2,cpu->cr3);
			if(n==0) {
				dolog("HB NT first regs eax=%08x ecx=%08x edx=%08x ebx=%08x ebp=%08x esi=%08x edi=%08x CR0=%08x FS=%04x/%08x DS=%08x ES=%08x CS=%08x\\n",lreg32(0),lreg32(1),lreg32(2),lreg32(3),lreg32(5),lreg32(6),lreg32(7),cpu->cr0,cpu->seg[SEG_FS].sel,cpu->seg[SEG_FS].base,cpu->seg[SEG_DS].base,cpu->seg[SEG_ES].base,cpu->seg[SEG_CS].base);
				uword a[]={cpu->cr2,cpu->ip+cpu->seg[SEG_CS].base,0xffdff000,0xfffe0000};
				for(unsigned k=0;k<4;k++) {
					uword la=a[k],pd=(cpu->cr3&~0xfff)+(la>>22)*4,pe=0,te=0;
					if(pd<=cpu->phys_mem_last-3) {
						pe=pload32(cpu,pd);
						uword pt=(pe&~0xfff)+((la>>12)&1023)*4;
						if((pe&1)&&pt<=cpu->phys_mem_last-3) te=pload32(cpu,pt);
					}
					dolog("HB NT first walk la=%08x pde=%08x pte=%08x\\n",la,pe,te);
					if(k==1 && (te&1)) {
						uword pa=(te&~0xfff)+(la&0xfff);
						if(pa<=cpu->phys_mem_last-15 && (la&0xfff)<=0xff0) {
							dolog("HB NT first opcode");
							for(unsigned b=0;b<16;b++) dolog(" %02x",pload8(cpu,pa+b));
							dolog("\\n");
						}
					}
				}
			}
		}
		int original = cpu->excno;
		uword original_err = cpu->excerr, original_cr2 = cpu->cr2;
		uword original_sp = lreg32(4);
		if (!call_isr(cpu, original, pusherr, 1)) {
			dolog("HB NT exception delivery: first=%d err=%08x cr2=%08x secondary=%d err=%08x cr2=%08x oldsp=%08x idt=%08x/%04x gdt=%08x/%04x\\n",
			      original, original_err, original_cr2, cpu->excno, cpu->excerr, cpu->cr2, original_sp, cpu->idt.base, cpu->idt.limit, cpu->gdt.base, cpu->gdt.limit);
			uword probes[] = { original_cr2, cpu->cr2, original_sp, cpu->ip, cpu->idt.base };
			for (unsigned k=0; k<sizeof(probes)/sizeof(probes[0]); k++) {
				uword la=probes[k], pd=(cpu->cr3&~0xfff)+(la>>22)*4;
				uword pe=0, te=0;
				if(pd <= cpu->phys_mem_last-3) {
					pe=pload32(cpu,pd);
					uword pt=(pe&~0xfff)+((la>>12)&1023)*4;
					if((pe&1) && pt<=cpu->phys_mem_last-3) te=pload32(cpu,pt);
				}
				dolog("HB NT walk la=%08x pde=%08x pte=%08x\\n",la,pe,te);
			}
			int secondary=cpu->excno;
			for(unsigned n=total>24?total-24:0;n<total;n++){
				struct HBTrace *t=&history[n%24];
				dolog("HB NT recent %u ex=%d err=%08x ip=%08x sp=%08x cr2=%08x cr3=%08x\\n",n,t->ex,t->err,t->ip,t->sp,t->cr2,t->cr3);
			}
			// Inspection only: recover #DF descriptor through current paging.
			OptAddr inspect; int oldexc=cpu->excno; uword olderr=cpu->excerr,oldcr2=cpu->cr2;
			if(translate_laddr(cpu,&inspect,1,cpu->idt.base+8*8,4,0)){
				uword low=load32(cpu,&inspect);
				if(translate_laddr(cpu,&inspect,1,cpu->idt.base+8*8+4,4,0))
					dolog("HB NT vector8 gate=%08x:%08x TR=%04x\\n",load32(cpu,&inspect),low,cpu->seg[SEG_TR].sel);
			}
			cpu->excno=oldexc;cpu->excerr=olderr;cpu->cr2=oldcr2;
			bool orig_contrib=(original==EX_DE || (original>=EX_TS && original<=EX_GP));
			bool next_contrib=(secondary==EX_DE || (secondary>=EX_TS && secondary<=EX_GP));
			if(original==EX_DF) {
				dolog("HB NT triple fault during double-fault delivery\\n");
				cpu_abort(cpu,-1);
			}
			if((orig_contrib && next_contrib) ||
			   (original==EX_PF && (next_contrib || secondary==EX_PF))) {
				cpu->excno=EX_DF; cpu->excerr=0;
				dolog("HB NT delivering architectural double fault\\n");
			}
			// Try the second exception (or #DF) from the original instruction.
			cpu->next_ip=cpu->ip;
			int next=cpu->excno;
			bool next_push=(next==EX_DF || next==EX_TS || next==EX_NP ||
			                next==EX_SS || next==EX_GP || next==EX_PF);
			if(!call_isr(cpu,next,next_push,1)) {
				if(next!=EX_DF) {
					// A further fault is classified by the same pair rules.
					int third=cpu->excno;
					bool next_c=(next==EX_DE || (next>=EX_TS && next<=EX_GP));
					bool third_c=(third==EX_DE || (third>=EX_TS && third<=EX_GP));
					if((next_c && third_c)||(next==EX_PF && (third_c || third==EX_PF))) {
						cpu->excno=EX_DF;cpu->excerr=0;cpu->next_ip=cpu->ip;
						if(call_isr(cpu,EX_DF,true,1))return;
					}
				}
				dolog("HB NT nested exception could not be delivered: vector=%d err=%08x cr2=%08x; halted\\n",cpu->excno,cpu->excerr,cpu->cr2);
				cpu_abort(cpu,-1);
			}
		}'''
assert s.count(old)==1
s=s.replace(old,new)
for line in (
    'TRY1(translate_laddr(cpu, &meml, 1, base + off, 4, 0));',
    'TRY1(translate_laddr(cpu, &meml, 1, base + off + 4, 4, 0));',
):
    # Only replace IDT reads inside the protected-mode section.
    start=s.index('/* PROTECTED-MODE */',s.index('static bool IRAM_ATTR call_isr'))
    a=s[:start]; b=s[start:]
    assert line in b
    s=a+b.replace(line,line.replace('TRY1','TRY'),1)
p.write_text(s)
