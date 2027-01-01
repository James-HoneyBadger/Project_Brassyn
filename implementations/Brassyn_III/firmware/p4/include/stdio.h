#pragma once
#include <stddef.h>
#include <sys/types.h>
typedef struct HBFile FILE;
extern FILE *hb_stderr, *hb_stdout;
#define stderr hb_stderr
#define stdout hb_stdout
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define fopen hb_fopen
#define fclose hb_fclose
#define fread hb_fread
#define fwrite hb_fwrite
#define fseek hb_fseeko
#define fseeko hb_fseeko
#define ftell hb_ftello
#define ftello hb_ftello
#define fflush hb_fflush
#define fprintf hb_fprintf
#define printf hb_printf
#define putchar hb_putchar
#define perror hb_perror
#define freopen hb_freopen
#define setlinebuf hb_setlinebuf
FILE *hb_fopen(const char *,const char *);
FILE *hb_freopen(const char *,const char *,FILE *);
void hb_setlinebuf(FILE *);
int hb_fclose(FILE *);
size_t hb_fread(void *,size_t,size_t,FILE *);
size_t hb_fwrite(const void *,size_t,size_t,FILE *);
int hb_fseeko(FILE *,off_t,int);
off_t hb_ftello(FILE *);
int hb_fflush(FILE *);
int hb_fprintf(FILE *,const char *,...);
int hb_printf(const char *,...);
int hb_putchar(int);
void hb_perror(const char *);
