#pragma once
struct FakeSPI{void begin(int a,int b,int c,int d){assert(a==40&&b==39&&c==14&&d==12);}}SPI;
