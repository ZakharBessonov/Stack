#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "stack.h"
#include "helpfunc.h"
#include "stackfunctions.h"
#include "consts.h"

#ifdef HASH_DJB2
extern unsigned long hash;
#endif

extern FILE* logfile;

void StackDump(Stack* stk, const char* file, const char* func, int line)
{
    int errors = StackVerify(stk);
    fprintf(logfile, "\nStackDump from %s at %s:%d\n"
                     "stack [%p]\n", func, file, line, stk);

#if defined(CANARY_PROTECT) || defined(HASH_DJB2)
    if (errors & DAMAGED_STACK)
    {
        fprintf(logfile, "The protection was triggered. The stack is damaged.\n");
        fflush(logfile);
        return;
    }
#endif
    if (errors & NULL_STACK_POINTER)
    {
        fprintf(logfile, "There is no stack at all. Oops.\n");
        fflush(logfile);
        return;
    }

    fprintf(logfile, "{\n"
                     "   capacity = %zd ", stk->capacity);
    if (errors & BAD_CAPACITY)
    {
        fprintf(logfile, "(BAD_CAPACITY)\n");
    }
    else
    {
        fprintf(logfile, "\n");
    }

    fprintf(logfile, "   size = %zd ", stk->size);
    if (errors & BAD_SIZE)
    {
        fprintf(logfile, "(BAD_SIZE)\n");
    }
    else
    {
        fprintf(logfile, "\n");
    }

    fprintf(logfile, "   data[%p] ", stk->data);
    if (errors & NULL_DATA_POINTER)
    {
        fprintf(logfile, "(NULL_DATA_POINTER)\n"
                         "}\n");
        fflush(logfile);
        return;
    }
    else
    {
        fprintf(logfile, "\n");
    }

    bool isCapacityValid = !(errors & BAD_CAPACITY);
    bool isSizeValid     = !(errors & BAD_SIZE);

    if (isCapacityValid)
    {
        fprintf(logfile, "   {\n");
        for (ssize_t i = 0; i < stk->capacity; i++)
        {
            if (isSizeValid && i < stk->size)
            {
                fprintf(logfile, "      *");
            }
            else
            {
                fprintf(logfile, "       ");
            }
            fprintf(logfile, "[%zd] = ", i);
            FprintfStack_t(logfile, stk->data[i], "\n");
        }

        fprintf(logfile, "   }\n"
                         "}\n");

        if (isCapacityValid && isSizeValid)
        {
            fprintf(logfile, "No errors found\n");
        }
    }

    fflush(logfile);
}

int StackVerify(Stack* stk)
{
    int errors = 0;

#ifdef CANARY_PROTECT
    if (*(char*)(stk) != '!' || *((char*)stk + sizeof(Stack) - 8) != '!')
    {
        return DAMAGED_STACK;
    }
#endif

#ifdef HASH_DJB2
    if (Hash(stk) != hash)
    {
        return DAMAGED_STACK;
    }
#endif

    if (stk == NULL)
    {
        return NULL_STACK_POINTER;
    }

    if (stk->capacity < 0)
    {
        errors |= BAD_CAPACITY;
    }

    if (stk->size < 0 || stk->size > stk->capacity)
    {
        errors |= BAD_SIZE;
    }

    if (stk->data == NULL)
    {
        errors |= BAD_SIZE;
        return errors;
    }

    return errors;
}

int StackCtor(Stack* stk, ssize_t newCapacity)
{
    if (stk == NULL)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "A null pointer to stk was passed. Action canceled.\n");
        return NULL_STACK_POINTER;
    }

    if (newCapacity < 0)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "Invalid capacity transferred. Action cancelled.\n");
        return BAD_CAPACITY;
    }

    // Смысловое содержание функции
    Stack_t* tempPt = (Stack_t*) calloc((size_t)newCapacity, sizeof(Stack_t));
    if (tempPt == NULL)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "An error occurred while allocating memory for stack. Action cancelled.\n");
        return NULL_DATA_POINTER;
    }

    free(stk->data);    // The constructor must be passed a stack with data = NULL to avoid undefined behavior.

    stk->data = tempPt;
    stk->size = 0;
    stk->capacity = newCapacity;

#ifdef CANARY_PROTECT
    stk->canary1 = '!?MEOW#%';         // Canary protection
    stk->canary2 = '!?MEOW#%';
#endif

#ifdef HASH_DJB2
    hash = Hash(stk);
#endif
    //
    return STACK_OK;
}

int StackPush(Stack* stk, Stack_t newElem)
{
    int errors = StackVerify(stk);
    if (errors)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "A stack containing errors was passed. Action cancelled.\n");
        StackDump(stk, __FILE__, __func__, __LINE__);
        return errors;
    }

    // Смысловое содержание функции
    if (stk->size >= stk->capacity)
    {
        Stack_t* tempPt = (Stack_t*) realloc(stk->data, (2 * ((size_t)stk->capacity + 1)) * sizeof(Stack_t));
        if (tempPt == NULL)
        {
            PrintErrorInfo(__FILE__, __func__, __LINE__, "An out of memory condition occurred while automatically growing the data buffer. Action cancelled.\n");
            return NULL_DATA_POINTER;
        }

        stk->data = tempPt;
        size_t i = (size_t)stk->capacity;
        stk->capacity = 2 * ((ssize_t)stk->capacity + 1);
        memset(&stk->data[i], 0, sizeof(Stack_t)*(i + 2));
    }

    stk->data[stk->size] = newElem;
    stk->size++;

#ifdef HASH_DJB2
    hash = Hash(stk);
#endif
    //

    return STACK_OK;
}

Stack_t StackGetElem(Stack* stk)
{
    int errors = StackVerify(stk);
    if (errors)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "A stack containing errors was passed. Action cancelled.\n");
        StackDump(stk, __FILE__, __func__, __LINE__);
        return INT_MAX;
    }

    if (stk->size == 0)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "Attempting to get an element from an empty stack. Action cancelled.\n");
        return INT_MAX;
    }

    return stk->data[stk->size - 1];
}

int StackPop(Stack* stk, Stack_t* popElem)
{
    int errors = StackVerify(stk);
    if (errors)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "A stack containing errors was passed. Action cancelled.\n");
        StackDump(stk, __FILE__, __func__, __LINE__);
        return errors;
    }

    // Смысловое содержание функции
    if (stk->size == 0)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "Attempt to remove an element from an empty stack. Action cancelled.\n");
        return BAD_SIZE;
    }

    *popElem = stk->data[stk->size - 1];
    stk->data[stk->size - 1] = 0;
    stk->size--;

#ifdef HASH_DJB2
    hash = Hash(stk);
#endif
    //

    return STACK_OK;
}

int StackDtor(Stack* stk)
{
    int errors = StackVerify(stk);
    if (errors)
    {
        PrintErrorInfo(__FILE__, __func__, __LINE__, "A stack containing errors was passed. Action cancelled.\n");
        StackDump(stk, __FILE__, __func__, __LINE__);
        return errors;
    }

    // Смысловое содержание функции
    free(stk->data);
    stk->data = NULL;
    stk->size = 0;
    stk->capacity = 0;

#ifdef CANARY_PROTECT
    stk->canary1 = 0;
    stk->canary2 = 0;
#endif

#ifdef HASH_DJB2
    hash = 0;
#endif
    //
    return STACK_OK;
}

#ifdef HASH_DJB2

unsigned long Hash(Stack* stk)
{
    unsigned long tempHash = 5381;
    char* p1 = (char*)stk;
    char* p2 = (char*)stk + sizeof(Stack) - 8;

    for (int i = 0; p1 + i <= p2; i++)
    {
        tempHash = ((tempHash << 5) - tempHash) + (unsigned long)(*(p1 + i));
    }

    return tempHash;
}

#endif
