#ifndef CK_H
#define CK_H
/* CheckIt for Linux 0.4 -- freestanding i386 Linux (kernel 2.2+), no libc. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef long iptr;
#define VERSION "0.4.4"

/* ---- runtime.c ---- */
int  sys3(int n, iptr a, iptr b, iptr c);
void write_fd(int fd, const char *p, int n);
void putstr(const char *s);
void putline(const char *s);
int  slen(const char *s);
int  streq(const char *a, const char *b);
int  begins(const char *text, const char *word);
int  contains(const char *text, const char *word);
void copystr(char *dst, const char *src, int max);
void catstr(char *dst, const char *src, int max);
int  file_read(const char *path, char *buf, int max);
int  file_write(const char *path, const char *buf, int n);
u32  now_us(void);
u32  muldiv(u32 a, u32 b, u32 c);          /* a*b/c without 64-bit math */
char *fmt_u(char *dst, u32 v, int width);  /* right-aligned in width, returns end */
char *fmt_fixed(char *dst, u32 v, int width, int decimals); /* v scaled by 10^decimals (1 or 2) */
char *fmt_hex(char *dst, u32 v, int digits);
u32  rate(u32 count, u32 us);               /* count per second, 32-bit safe */
void set_env(char **envp);
const char *get_env(const char *name);

/* ---- bench.c ---- */
struct bench_result { u32 dhrystones; u32 whet_kips; int dhry_ok; int whet_ok; };
void run_benchmarks(struct bench_result *r, int quick, int allow_fpu);
int  dhry_check(void);
u32  bench_dhry_loops_for(u32 target_ms);
u32  bench_whet_loops_for(u32 target_ms);
u32  bench_dhry_pass(u32 loops, int *ok);     /* returns elapsed microseconds */
u32  bench_whet_pass(u32 loops, int *ok);

/* ---- ui.c ---- */
#define W 80
#define H 25
enum { UM_CP437, UM_UTF8, UM_DEC };
/* attribute = (bg<<4)|fg, VGA colours */
#define A_NORM   0x17   /* grey on blue */
#define A_BRIGHT 0x1F   /* white on blue */
#define A_MENU   0x13   /* cyan on blue */
#define A_SEL    0x30   /* black on cyan */
#define A_BLUE   0x11
/* CP437 codes */
#define B_V   0xB3
#define B_H   0xC4
#define B_TL  0xDA
#define B_TR  0xBF
#define B_BL  0xC0
#define B_BR  0xD9
#define B_LT  0xC3
#define B_RT  0xB4
#define B_TT  0xC2
#define B_BT  0xC1
#define B_X   0xC5
#define D_V   0xBA
#define D_H   0xCD
#define D_TL  0xC9
#define D_TR  0xBB
#define D_BL  0xC8
#define D_BR  0xBC
#define G_FULL  0xDB
#define G_LEFT  0xDD
#define G_RIGHT 0xDE
#define G_SQ    0xFE
#define G_CHK   0xFB
struct cell { u8 ch, at; };
extern struct cell scr[H][W];
extern int ui_mode;
extern int ui_is_console;
extern int ui_force_mode;   /* -1 = auto */
void ui_clear(int at);
void ui_put(int x, int y, int ch, int at);
void ui_str(int x, int y, const char *s, int at);
void ui_hfill(int x, int y, int n, int ch, int at);
void ui_vfill(int x, int y, int n, int ch, int at);
void ui_box_single(int x1, int y1, int x2, int y2, int at);
void ui_box_double(int x1, int y1, int x2, int y2, int at);
int  ui_open(void);
void ui_close(void);
void ui_flush(void);
void ui_repaint(void);     /* force a full redraw on the next flush */
void ui_dump(void);        /* hex dump of scr[] for verification against screenshots */
enum { K_NONE=0, K_UP=0x101, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_PGUP, K_PGDN,
       K_F1=0x111, K_F2, K_F3, K_F4, K_F5, K_QUIT=0x1FF, K_ESC=27, K_ENTER='\n', K_BS=8 };
int  ui_getkey(void);
int  ui_key_pending(void);
void ui_detect_terminal(char *name, int max, char *reply, int rmax);
int  ui_pick_mode(void);

/* ---- conf.c ---- */
struct ref { char name[28]; u32 dhry; u32 whet10;   /* whet10 = Whetstone K * 10 */
             u32 vid; u32 disk10; u32 aseek10; u32 tseek10; };  /* direct video cps; disk K/s*10; seeks ms*10 (0 = none) */
#define MAXREF 40
struct conf { u32 dscale, wscale, vscale, kscale; char baseline[28]; struct ref refs[MAXREF]; int nrefs; };
extern struct conf cfg;
extern const char *conf_path;
void conf_defaults(void);
int  conf_load(void);
int  conf_save(void);
struct ref *conf_find(const char *name);
int  conf_add(const char *name, u32 dhry, u32 whet10);
struct ref *conf_slot(const char *name);
void apply_scale(const struct bench_result *r, u32 *dhry, u32 *whet10);

/* ---- iob.c: video and disk measurements (raw, unscaled) ---- */
int  iob_video(u32 *cps);                           /* direct text-mode video, chars/s; 0 ok, <0 error */
int  iob_disk_open(char *name, u32 *size_kb);       /* first readable disk; name like "hda" */
int  iob_disk_transfer(u32 *kb10);                  /* sequential read, K/s*10 */
int  iob_disk_seek(u32 *avg10, u32 *trk10);         /* ms*10 (floor 1) */
extern int iob_abort;

/* ---- hw.c ---- */
struct hw {
    char kernel[40], cpu[72], mhz[24], fpu[16];
    char installed[28], usable[28], swap[28];
    char video[64], vram[40], bios_date[16];
    char hd[4][64]; int nhd;
    char par[40], ser[48];
    int have_fpu;
};
extern struct hw hw;
void hw_scan(void);
extern const char *mem_path;
void dump_vbios(void);
void wd_decode(const u8 id[15],u8 pr5,u8 pr1,char *name,int nmax,char *vram,int vmax);
void dump_vga_regs(void);
int  cmos_read(u8 out[128]);
#endif
