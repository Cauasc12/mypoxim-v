"""Compare Poxim-V instruction results with the professor's GDB/QEMU log."""

import argparse
import sys
from pathlib import Path
import re
from difflib import SequenceMatcher

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('c_trace', type=Path)
parser.add_argument('qemu_log', type=Path)
parser.add_argument('c_terminal', type=Path)
parser.add_argument('qemu_terminal', type=Path)
parser.add_argument('expected_terminal', type=Path)
parser.add_argument('--allow-fetch-mtval-zero', action='store_true',
                    help='allow C mtval=0 where QEMU reports the faulting PC')
args = parser.parse_args()

c_all_lines = args.c_trace.read_text().splitlines()
c_lines = [line for line in c_all_lines if line.startswith('0x')]
q_all_lines = args.qemu_log.read_text().splitlines()
q_records = []
registers = {}
for line in q_all_lines:
    if line.startswith('|'):
        registers.update({name: int(value, 16) for name, value in re.findall(r'\b([a-z][a-z0-9]*)=0x([0-9a-f]{8})', line)})
    elif line.startswith('=> 0x'):
        pc = int(line[3:13], 16)
        q_records.append((pc, registers.copy()))

c_pcs = [int(line[0:10], 16) for line in c_lines]
q_pcs = [record[0] for record in q_records]
mapping = {}
for tag, i, iend, j, jend in SequenceMatcher(None, c_pcs, q_pcs, autojunk=False).get_opcodes():
    if tag == 'equal':
        mapping.update((i + n, j + n) for n in range(iend - i))

non_writers = {'sb', 'sh', 'sw', 'beq', 'bne', 'blt', 'bge', 'bltu', 'bgeu', 'ecall', 'ebreak', 'mret'}
checked = 0
unparsed = []
diffs = []
expected_writes = {}
for i, line in enumerate(c_lines):
    if i not in mapping:
        continue
    mnemonic = line[11:18].strip()
    if mnemonic in non_writers:
        continue
    dest = line[18:38].strip().split(',')[0]
    if dest == 'zero':
        continue
    result = line[38:]
    if not result.startswith(dest + '='):
        if not mnemonic in {'jal', 'jalr'} or f',{dest}=' not in result:
            unparsed.append((i+1, line))
            continue
    if mnemonic.startswith('csr'):
        m = re.search(r'\b' + dest + r'=\w+=0x([0-9a-f]{8})', result)
        if not m:
            unparsed.append((i+1, line))
            continue
        expected = int(m.group(1), 16)
    else:
        if result.startswith(dest + '='):
            part = result[len(dest)+1:]
        else:
            part = result.split(f',{dest}=',1)[1]
        values = re.findall(r'=0x([0-9a-f]{8})|^0x([0-9a-f]{8})', part)
        if not values:
            m = re.search(r'=(\d+)$', part)
            if not m:
                unparsed.append((i+1, line))
                continue
            expected = int(m.group(1))
        else:
            expected = int(next(x for x in reversed(values[-1]) if x),16)
    j = mapping[i]
    if j+1 >= len(q_records):
        continue
    got = q_records[j+1][1].get(dest)
    expected_writes[i]=(dest,expected)
    checked += 1
    if got != expected:
        diffs.append((i+1, j+1, hex(c_pcs[i]), mnemonic, dest, hex(expected), hex(got) if got is not None else None, line))

print('C instructions', len(c_lines), 'QEMU instructions',len(q_records),'aligned',len(mapping))
print('GPR writes compared',checked,'unparsed',len(unparsed),'differences',len(diffs))
from collections import Counter
print('unparsed mnemonics',Counter(line[11:18].strip() for _,line in unparsed))
for value in unparsed[:8]:print('UNPARSED',value)
for value in diffs[:15]:print('DIFF',value)

csr_checks=[]
csr_diffs=[]
for i,line in enumerate(c_lines):
    if i not in mapping or not line[11:18].strip().startswith('csr'):
        continue
    csr=line[18:38].strip().split(',')[1]
    if csr not in {'mstatus','mie','mtvec','mepc','mcause','mtval','mip'}:
        continue
    j=mapping[i]
    if j+1>=len(q_records):continue
    m=re.search(r'=0x([0-9a-f]{8})$',line)
    if not m:continue
    expected=int(m.group(1),16)
    got=q_records[j+1][1].get(csr)
    csr_checks.append((i+1,csr))
    if expected!=got:
        csr_diffs.append((i+1,hex(c_pcs[i]),csr,hex(expected),hex(got) if got is not None else None,line))
print('CSR writes compared',len(csr_checks),'differences',len(csr_diffs))
for value in csr_diffs[:20]:print('CSR_DIFF',value)

known={}
state_checks=0
state_diffs=[]
for i,line in enumerate(c_lines):
    if i not in mapping:continue
    qstate=q_records[mapping[i]][1]
    for name,want in known.items():
        state_checks+=1
        if qstate.get(name)!=want:
            state_diffs.append((i+1,hex(c_pcs[i]),name,hex(want),hex(qstate[name])))
    if i in expected_writes:
        name,want=expected_writes[i]
        known[name]=want
print('Known GPR pre-state comparisons',state_checks,'differences',len(state_diffs),'known final registers',len(known))
for value in state_diffs[:15]:print('STATE_DIFF',value)

mem_checks=0
mem_diffs=[]
widths={'lb':1,'lbu':1,'lh':2,'lhu':2,'lw':4,'sb':1,'sh':2,'sw':4}
for i,line in enumerate(c_lines):
    mnemonic=line[11:18].strip()
    if i not in mapping or mnemonic not in widths:continue
    operand=line[18:38].strip()
    m=re.match(r'(\w+),0x([0-9a-f]{3})\((\w+)\)',operand)
    r=re.search(r'mem\[0x([0-9a-f]{8})\]=0x([0-9a-f]+)',line[38:])
    if not m or not r:
        mem_diffs.append((i+1,'unparsed',line))
        continue
    reg,imm,base=m.groups()
    qstate=q_records[mapping[i]][1]
    offset=int(imm,16)
    if offset&0x800:offset-=0x1000
    addr=(qstate[base]+offset)&0xffffffff
    traced_addr=int(r.group(1),16)
    mem_checks+=1
    if addr!=traced_addr:
        mem_diffs.append((i+1,'address',hex(addr),hex(traced_addr),line))
    if mnemonic in {'sb','sh','sw'}:
        value=qstate[reg]&((1<<(8*widths[mnemonic]))-1)
        traced_value=int(r.group(2),16)
        if value!=traced_value:
            mem_diffs.append((i+1,'store value',hex(value),hex(traced_value),line))
print('Memory access address/store-value comparisons',mem_checks,'differences',len(mem_diffs))
for value in mem_diffs[:15]:print('MEM_DIFF',value)

c_traps=[]
for line in c_all_lines:
    m=re.match(r'^>(exception|interrupt):(\w+)\s+cause=0x([0-9a-f]+),epc=0x([0-9a-f]+),tval=0x([0-9a-f]+)',line)
    if m:c_traps.append((m.group(1),m.group(2),*[int(m.group(k),16) for k in (3,4,5)]))
q_traps=[]
for line in q_all_lines:
    m=re.search(r'trap @ hart:\d+, async:(\d+), cause:([0-9a-f]+), epc:0x([0-9a-f]+), tval:0x([0-9a-f]+), desc=(\w+)',line)
    if m:q_traps.append((int(m.group(1)),int(m.group(2),16),int(m.group(3),16),int(m.group(4),16),m.group(5)))
trap_diffs=[]
mtval_diffs=[]
for i,(ct,qt) in enumerate(zip(c_traps,q_traps),1):
    if (ct[2],ct[3])!=(qt[1] | (qt[0]<<31),qt[2]):
        trap_diffs.append((i,ct,qt))
    if ct[4]!=qt[3]:
        mtval_diffs.append((i,ct,qt))
print('Traps C/QEMU',len(c_traps),len(q_traps),'cause/EPC differences',len(trap_diffs),'mtval differences',len(mtval_diffs))
for value in trap_diffs[:10]:print('TRAP_DIFF',value)
for value in mtval_diffs[:10]:print('MTVAL_DIFF',value)

c_uart=args.c_terminal.read_bytes()
q_uart=args.qemu_terminal.read_bytes()
expected_uart=args.expected_terminal.read_bytes()
print('UART bytes C/QEMU/expected',len(c_uart),len(q_uart),len(expected_uart),
      'all identical',c_uart==q_uart==expected_uart)

known_mtval_only=all(
    ct[1]=='instruction_fault' and ct[4]==0 and qt[3]==ct[3]
    for _,ct,qt in mtval_diffs
)
ok=(len(mapping)==len(c_lines) and not unparsed and not diffs and not csr_diffs
    and not state_diffs and not mem_diffs and len(c_traps)==len(q_traps) and not trap_diffs
    and c_uart==q_uart==expected_uart
    and (not mtval_diffs or args.allow_fetch_mtval_zero and known_mtval_only))
sys.exit(0 if ok else 1)
