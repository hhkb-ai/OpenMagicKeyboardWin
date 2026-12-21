// Test-only definitions for the pure report transformer. No WDF simulation.
#pragma once
#include <string.h>
typedef unsigned char UCHAR, BOOLEAN;
typedef unsigned short USHORT;
#define VOID void
#define TRUE 1
#define FALSE 0
#define RtlZeroMemory(p,n) memset(p,0,n)
