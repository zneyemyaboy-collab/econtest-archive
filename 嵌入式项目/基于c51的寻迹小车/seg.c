#include <reg52.h>
#include "seg.h"
#include "key.h"

unsigned char table[]={0xc0,0xf9,0xa4,0xb0,0x99,0x92,0x82,0xf8,0x80,0x90,0x88,0x83,0xc6,0xa1,0x86,0x8e};

/*
	数码管显示数字
	@n:需要显示的数字
*/

void dispay_seg(int n)
{
	W0=1,W1=1,W2=1,W3=1;
	
	P0 = table[n/1000%10];
	W0=0; //打开第一个数码管
	delay_ms(4);

  	P0 = table[n/100%10];
	W0=1;
	W1=0;
	delay_ms(4);

	P0 = table[n/10%10];
	W1=1;
	W2=0;	
	delay_ms(4);

	P0 = table[n%10];
	W2=1;
	W3=0;
	delay_ms(4);
}


