#include "mppt.h"
 


 
//*********** Structure Init Function ****//
void MPPT_PNO_F_init(MPPT_PNO_F *v)
{
	v->Ipv=0;
	v->Vpv=0;
	v->DeltaPmin=(0.0003);
	v->MaxVolt=(36);
	v->MinVolt=0;
	v->Stepsize=(0.05);
	v->VmppOut=0;
	v->DeltaP=0;
	v->PanelPower=0;
	v->PanelPower_Prev=0;
	v->mppt_enable=1;
	v->mppt_first=1;
}
 
//*********** Function Definition ********//
void MPPT_PNO_F_FUNC(MPPT_PNO_F *v)
{
if(v->mppt_enable==1)
{
			v->PanelPower=(v->Vpv*v->Ipv);
			v->DeltaP=v->PanelPower-v->PanelPower_Prev;
			if (v->DeltaP > v->DeltaPmin)
			{
				v->VmppOut=v->Vpv+v->Stepsize;
			}
			else
			{
				if (v->DeltaP < -v->DeltaPmin)
				{
					v->Stepsize=-v->Stepsize;
					v->VmppOut=v->Vpv+v->Stepsize;
				}
			}
			v->PanelPower_Prev = v->PanelPower;
//
}
	if (v->mppt_enable==0)
	{

			v->VmppOut= v->Vpv - (v->Stepsize*10.0f);
			v->mppt_enable=1;
			v->PanelPower_Prev=v->PanelPower;

	}
			while(v->mppt_first)
			{
				v->mppt_enable=0;
				v->mppt_first--;
			}
		if(v->VmppOut < v->MinVolt) v->VmppOut = v->MinVolt;
		if(v->VmppOut > v->MaxVolt) v->VmppOut = v->MaxVolt;


}