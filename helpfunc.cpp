#include <stdio.h>
#include <time.h>
#include <stdarg.h>

#include "stack.h"
#include "consts.h"

extern FILE* logfile;

void PrintErrorInfo(const char* file, const char* func, int line, const char* message, ...)
{
    time_t var1 = time(NULL);
    fprintf(logfile, "%.24s %s %s:%d ", ctime(&var1), func, file, line);

    va_list arg_ptr;
    va_start(arg_ptr, message);

    vfprintf(logfile, message, arg_ptr);
    fflush(logfile);

    va_end(arg_ptr);
}

void FprintfStack_t(FILE* fp, Stack_t elem, const char* afterword)
{
    fprintf(fp, "%d%s", elem, afterword);
    fflush(fp);
}
