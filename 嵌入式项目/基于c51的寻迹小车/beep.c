#include <reg52.h>

/*
   beep_ctrl:·äÃùÆ÷¿ØÖÆº¯Êı
   @beep_state:·äÃùÆ÷×´Ì¬
*/

void beep_ctrl(int beep_state)
{
	if(beep_state)//¹Ø±Õ·äÃùÆ÷
	{
		 P0 |=1<<7;
	}
	else
	{
		 P0 &=~(1<<7);
	}

}
