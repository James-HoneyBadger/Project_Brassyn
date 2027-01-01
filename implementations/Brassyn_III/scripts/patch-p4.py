from pathlib import Path
p=Path('misc.c');s=p.read_text();a=s.index('#ifndef BUILD_ESP32');b=s.index('/* sysprog21/semu */',a)
s=s[:a]+'''void CaptureKeyboardInput(void) {}
static int ReadKBByte(void) { return -1; }
static int IsKBHit(void) { return 0; }
'''+s[b:]
p.write_text(s)
p=Path('ide.c');s=p.read_text().replace('if (!bf->f)\n        return -1;', 'if (!bf->f || n<0 || sector_num>bf->nb_sectors || (uint64_t)n>bf->nb_sectors-sector_num)\n        return -1;',1)
s=s.replace('fseeko(bf->f, bf->start_offset + sector_num * SECTOR_SIZE, SEEK_SET);\n        fread(buf, 1, n * SECTOR_SIZE, bf->f);','if (fseeko(bf->f, bf->start_offset + sector_num * SECTOR_SIZE, SEEK_SET) || fread(buf, 1, n * SECTOR_SIZE, bf->f)!=(size_t)n*SECTOR_SIZE) return -1;')
s=s.replace('switch(bf->mode) {','if (n<0 || sector_num>bf->nb_sectors || (uint64_t)n>bf->nb_sectors-sector_num) return -1;\n    switch(bf->mode) {',1)
s=s.replace('fseeko(bf->f, bf->start_offset + sector_num * SECTOR_SIZE, SEEK_SET);\n        fwrite(buf, 1, n * SECTOR_SIZE, bf->f);\n        ret = 0;', 'ret = fseeko(bf->f, bf->start_offset + sector_num * SECTOR_SIZE, SEEK_SET) || fwrite(buf, 1, n * SECTOR_SIZE, bf->f)!=(size_t)n*SECTOR_SIZE ? -1 : 0;')
p.write_text(s)

# Read the emulated VGA CRTC without disturbing the guest's register index.
p=Path('vga.c')
with p.open('a') as f:
    f.write('''
int hb_vga_text_cursor(VGAState *s, unsigned *start, unsigned *row, unsigned *col) {
    unsigned width = s->cr[1] + 1;
    *start = (s->cr[0x0c] << 8) | s->cr[0x0d];
    unsigned pos = (s->cr[0x0e] << 8) | s->cr[0x0f];
    unsigned offset = (pos - *start) & 0xffff;
    *row = offset / width;
    *col = offset % width;
    return width == 80 && *row < 25 && !(s->cr[0x0a] & 0x20);
}
int hb_vga_mode(VGAState *s) { return s->graphic_mode; }
''')
