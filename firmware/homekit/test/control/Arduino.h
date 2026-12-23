#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
using std::min; using std::max;
#define constrain(x,a,b) ((x)<(a)?(a):(x)>(b)?(b):(x))
extern uint32_t NOW; inline uint32_t millis(){return NOW;}
struct Ser{template<class...A>void printf(const char*f,A...a){::printf("      ");::printf(f,a...);}void println(const char*s){::printf("      %s\n",s);}};extern Ser Serial;
