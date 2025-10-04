#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "stack.h"
#include "consts.h"
#include "stackfunctions.h"

FILE* logfile = NULL;
FILE* input   = NULL;

#ifdef HASH_DJB2
unsigned long hash = 0;
#endif

int main()
{
    logfile = fopen(LOG_FILE_NAME, "w");

    char filename[MAXSIZE] = "";
    scanf("%s", filename);

    Stack stk1 = {};
    StackCtor(&stk1, 2);

    //memset(&stk1, 0, 1);

    printf("%p &stk1\n", &stk1);
    //printf("%p &stk1.canary1\n", &stk1.canary1);
    printf("%p &stk1.data\n", &stk1.data);
    printf("%p &stk1.size\n", &stk1.size);
    printf("%p &stk1.capacity\n", &stk1.capacity);
    //printf("%p &stk1.canary2\n", &stk1.canary2);
    printf("%zu sizeof(stk1)\n", sizeof(stk1));
    printf("%zu sizeof(ssize_t)\n", sizeof(ssize_t));
    //printf("%c, %c\n", *(char*)(&stk1), *((char*)&stk1 + sizeof(stk1) - 8));

    StackDump(&stk1, __FILE__, __func__, __LINE__);
    StackPush(&stk1, 4);
    StackPush(&stk1, 5);
    StackPush(&stk1, 6);
    StackDump(&stk1, __FILE__, __func__, __LINE__);

    int temp = 0;
    memset((char*)&stk1 + 6, 0, 50);
    StackDump(&stk1, __FILE__, __func__, __LINE__);
    StackPop(&stk1, &temp);

    fclose(logfile);

    return 0;
}
