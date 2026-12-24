// crt.h - the C library functions the game uses, declared without system headers so the
// oracle build needs none. The oracle runs the original's own copy of each.
#pragma once
#include "types.h"
extern "C" {
void* memcpy(void* d, const void* s, size_t n);
void* memmove(void* d, const void* s, size_t n);
void* memset(void* d, int c, size_t n);
int memcmp(const void* a, const void* b, size_t n);
size_t strlen(const char* s);
char* strcpy(char* d, const char* s);
char* strcat(char* d, const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, size_t n);
char* strncpy(char* d, const char* s, size_t n);
char* strchr(const char* s, int c);
char* strrchr(const char* s, int c);
char* strstr(const char* a, const char* b);
char* strncat(char* d, const char* s, size_t n);
int _stricmp(const char* a, const char* b);
size_t wcslen(const wchar_t* s);
int rand(void);
void* malloc(size_t n);
void* calloc(size_t n, size_t size);
void* realloc(void* p, size_t n);
void free(void* p);
int atexit(void (*fn)());
int sprintf(char* d, const char* fmt, ...);
int _snprintf(char* d, size_t n, const char* fmt, ...);
int sscanf(const char* s, const char* fmt, ...);
int atoi(const char* s);
int tolower(int c);
int toupper(int c);
int isspace(int c);
void qsort(void* base, size_t n, size_t size, int (*cmp)(const void*, const void*));
double sin(double x);
double cos(double x);
double tan(double x);
double atan2(double y, double x);
double sqrt(double x);
double pow(double x, double y);
double exp(double x);
double log(double x);
double fabs(double x);
double floor(double x);
double ceil(double x);
double fmod(double x, double y);
double acos(double x);
double asin(double x);
double atan(double x);
}
