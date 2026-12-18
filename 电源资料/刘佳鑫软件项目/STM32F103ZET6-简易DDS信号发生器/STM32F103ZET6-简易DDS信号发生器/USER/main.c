#include "main.h"

/************************************************/
#define Area1_X_Start   0 
#define Area1_Y_Start   0
#define Area1_X_Stop    (Width - 1) 
#define Area1_Y_Stop    (Height / 2 - 1)

#define Area2_X_Start   0 
#define Area2_Y_Start   (Height / 2 + 1)
#define Area2_X_Stop    (Width - 1) 
#define Area2_Y_Stop    (Height - 1)

struct date_dac{
    u32 fre;
    float vol;
    u32 pha;
    u32 wave;
    u32 out;
};
struct date_dac Date_DAC1 = {1000,3.3,0,0,0}; 
struct date_dac Date_DAC2 = {1000,3.3,0,0,0};

int Date_Menu = 0;//用于选择输出口

// 波形数据数组
extern uint16_t WaveForm1[WAVE_LENGHT];
// 波形数据数组
extern uint16_t WaveForm2[WAVE_LENGHT];

#define DRAW_WAVE_LENGTH 32
// 正弦画图函数
u8 Sine_Draw[DRAW_WAVE_LENGTH] = {
128,152,176,198,217,233,245,252,
255,252,245,233,217,198,176,152,
127,103, 79, 57, 38, 22, 10,  3,
  1,  3, 10, 22, 38, 57, 79,103,
};
u8 Triangle_Draw[DRAW_WAVE_LENGTH] = {
128,144,160,176,192,208,224,240,
255,240,224,208,192,176,160,144,
128,112, 96, 80, 64, 48, 32, 16,
  0, 16, 32, 48, 64, 80, 96,112,
};
u8 Square_Draw[DRAW_WAVE_LENGTH] = {
255,255,255,255,255,255,255,255,
255,255,255,255,255,255,255,255,
  0,  0,  0,  0,  0,  0,  0,  0,
  0,  0,  0,  0,  0,  0,  0,  0,
};


void Init_ALL(void);
void Draw_Choice_Wave(u32 choice,u32 choice_ware); //画选择的波形图的函数
void Draw_Wave(u32 x1,u32 y1,u32 x2,u32 y2,u8 draw_date[DRAW_WAVE_LENGTH]);     //画选择的波形图的函数
void Draw_Selected(u32 choice); //画悬着框的函数
void Show_Parameter(void);
void Show_Choice_Open(u32 choice, u32 if_open);
double Show_Write(u32 choice,u32 choice_parameter);
void Function_Selection(u32 choice);
void DAC_Update(u32 choice);//DAC数据更新

int main(void)
{	 
    Init_ALL();
    
    u32 number = 0;
    while(1)
    {
        number = Get_A_Num_4x4();
        if(number != 0){    //判断是否有外部信号的输入
            Function_Selection(number);
        }
    }
}

/*
    全初始化函数
*/
void Init_ALL(void)
{
    delay_init();
    uart_init(115200U);
    Init_Key_4x4();
    MY_DAC_Init();
    LCD_Init();
    LCD_DrawLine(0,Height / 2,(Width - 1),Height / 2);  //画中心分割线
    /**********************************/
    Draw_Selected(Date_Menu);
    Draw_Choice_Wave(0,0);
    Draw_Choice_Wave(1,0);
    Show_Choice_Open(0,0);
    Show_Choice_Open(1,0);
    Show_Parameter();
}

/*
    功能选择函数
*/
void Function_Selection(u32 choice)
{
    switch(choice)
    {
        case 'A':{  //设置频率
            if(Date_Menu == 0){
                Date_DAC1.fre = Show_Write(Date_Menu,0);    //用于获取输入的数字并且判断是否合法
                Set_OUT1_Fre(Date_DAC1.fre);
                DAC_Update(Date_Menu);  //输出修改 
            }
            else{
                Date_DAC2.fre = Show_Write(Date_Menu,0);    //用于获取输入的数字并且判断是否合法
                Set_OUT2_Fre(Date_DAC2.fre);
                DAC_Update(Date_Menu);  //输出修改
            }
            break;
        }
        case 'B':{  //设置电压
            if(Date_Menu == 0){
                Date_DAC1.vol = Show_Write(Date_Menu,1);    //用于获取输入的数字并且判断是否合法
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC1.wave,Date_DAC1.vol);
                Set_Pha(Date_Menu,Date_DAC1.pha);
                DAC_Update(Date_Menu);  //DAC数据更新 
            }
            else{
                Date_DAC2.vol = Show_Write(Date_Menu,1);    //用于获取输入的数字并且判断是否合法
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC2.wave,Date_DAC2.vol);
                Set_Pha(Date_Menu,Date_DAC2.pha);
                DAC_Update(Date_Menu);  //DAC数据更新
            }
            break;
        }
        case 'C':{  //设置相位
            if(Date_Menu == 0){
                Date_DAC1.pha = Show_Write(Date_Menu,2);    //用于获取输入的数字并且判断是否合法
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC1.wave,Date_DAC1.vol); //重新更新数据防止后续更新相位出问题
                Set_Pha(Date_Menu,Date_DAC1.pha);   //修改pha
                DAC_Update(Date_Menu);  //DAC数据更新
                
            }
            else{
                Date_DAC2.pha = Show_Write(Date_Menu,2);    //用于获取输入的数字并且判断是否合法
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC2.wave,Date_DAC2.vol); //重新更新数据防止后续更新相位出问题
                Set_Pha(Date_Menu,Date_DAC2.pha);   //修改pha
                DAC_Update(Date_Menu);  //DAC数据更新      
            }
            break;
        }
        case 'D':{  //设置输出图形
            if(Date_Menu == 0){
                Date_DAC1.wave = Date_DAC1.wave == 2 ? 0 : Date_DAC1.wave + 1;
                Draw_Choice_Wave(Date_Menu,Date_DAC1.wave); //改变图片
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC1.wave,Date_DAC1.vol);
                Set_Pha(Date_Menu,Date_DAC1.pha);
                DAC_Update(Date_Menu);  
            }
            else{
                Date_DAC2.wave = Date_DAC2.wave == 2 ? 0 : Date_DAC2.wave + 1;
                Draw_Choice_Wave(Date_Menu,Date_DAC2.wave); //改变图片
                DAC_Out_Wave_Choice(Date_Menu,Date_DAC2.wave,Date_DAC2.vol);
                Set_Pha(Date_Menu,Date_DAC2.pha);
                DAC_Update(Date_Menu);  
            }
            break;
        }
        case '*':{  //选择控制的口和是否输出
            if(Date_Menu == 0){ //开启Date_Menu的输出
                Date_DAC1.out = Date_DAC1.out == 1 ? 0 : 1;
                Show_Choice_Open(Date_Menu,Date_DAC1.out);
                DAC_Update(Date_Menu);                 
            }
            else
            {
                Date_Menu = 0;
                Draw_Selected(Date_Menu);
            }
            break;
        }
        case '#':{  //选择控制的口和是否输出
            if(Date_Menu == 1){ //开启Date_Menu的输出
                Date_DAC2.out = Date_DAC2.out == 1 ? 0 : 1;
                Show_Choice_Open(Date_Menu,Date_DAC2.out);
                DAC_Update(Date_Menu);               
            }
            else
            {
                Date_Menu = 1;
                Draw_Selected(Date_Menu);
            }
            break;
        }
    }
}

//DAC数据更新
void DAC_Update(u32 choice)
{
    if(choice == 0)
    {
        DAC1_DMA_Restart();
        DAC1_Set(Date_DAC1.out);  
        DAC2_DMA_Restart();
    }
    else
    {
        DAC2_DMA_Restart();
        DAC2_Set(Date_DAC2.out);
        DAC1_DMA_Restart(); 
    }
}

/*
    画波形的选择
*/
void Draw_Choice_Wave(u32 choice,u32 choice_ware)
{
    u8 draw_wave_arr[DRAW_WAVE_LENGTH];
    switch(choice_ware)
    {
        case 0:{
            memcpy(draw_wave_arr, Sine_Draw, sizeof(draw_wave_arr));
            break;
        }
        case 1:{
            memcpy(draw_wave_arr, Triangle_Draw, sizeof(draw_wave_arr));
            break;
        }
        case 2:{
            memcpy(draw_wave_arr, Square_Draw, sizeof(draw_wave_arr));
            break;
        }
    }
    switch(choice)
    {
        case 0:{
            Draw_Wave((Area1_X_Start + 10),(Area1_Y_Start + 10),(Area1_X_Stop - 5),(u32)((Area1_Y_Stop - Area1_Y_Start) * 0.6) + Area1_Y_Start,draw_wave_arr);
            break;
        }
        case 1:{
            Draw_Wave((Area2_X_Start + 10),(Area2_Y_Start + 10),(Area2_X_Stop - 5),(u32)((Area2_Y_Stop - Area2_Y_Start) * 0.6) + Area2_Y_Start,draw_wave_arr);
            break;
        }
    }
}

/*
  画波形图  
*/
void Draw_Wave(u32 x1,u32 y1,u32 x2,u32 y2,u8 draw_date[DRAW_WAVE_LENGTH])
{
    float x_step = 1.0f * (x2 - x1) / DRAW_WAVE_LENGTH;
    float y_step = 1.0f * (y2 - y1) / 255;
    u32 x_last = x1;
    u32 y_last = y2 - draw_date[0] * y_step;
    u32 x_now = x1 + x_step;
    u32 y_now = y2 - draw_date[1] * y_step;
    for(int i = 2 ;i<DRAW_WAVE_LENGTH; i++)
    {
        LCD_Fill(x_last,y1,x_now,y2,WHITE);//每次画图前擦除要画图的位置
        LCD_DrawLine(x_last,y_last,x_now,y_now); 
        x_last = x_now;
        y_last = y_now;
        x_now = x_now + x_step;
        y_now = y2 - draw_date[i] * y_step;
    }
}

/*
    画框的函数
*/
void Draw_Frame(u32 choice,u32 color)
{
    switch(choice)
    {
        case 0:{
            LCD_Fill(Area1_X_Start,Area1_Y_Start,Area1_X_Stop,Area1_Y_Start + 2,color);
            LCD_Fill(Area1_X_Stop - 2,Area1_Y_Start,Area1_X_Stop,Area1_Y_Stop,color);
            LCD_Fill(Area1_X_Start,Area1_Y_Stop - 2,Area1_X_Stop,Area1_Y_Stop,color);
            LCD_Fill(Area1_X_Start,Area1_Y_Start,Area1_X_Start + 2,Area1_Y_Stop,color);
            break;
        }
        case 1:{
            LCD_Fill(Area2_X_Start,Area2_Y_Start,Area2_X_Stop,Area2_Y_Start + 2,color);
            LCD_Fill(Area2_X_Stop - 2,Area2_Y_Start,Area2_X_Stop,Area2_Y_Stop,color);
            LCD_Fill(Area2_X_Start,Area2_Y_Stop - 2,Area2_X_Stop,Area2_Y_Stop,color);
            LCD_Fill(Area2_X_Start,Area2_Y_Start,Area2_X_Start + 2,Area2_Y_Stop,color);
            break;
        }
    } 
}

/*
    画出被选中的状态   
    0表示第一个框  1表示第二个框
*/
void Draw_Selected(u32 choice)
{
    /*
    第一步先清除上一次的框
    第二步画这一次的框
    */
    Draw_Frame(!choice,WHITE);
    Draw_Frame(choice,RED);
}



/*
    核心参数只有三个
    频率 fre
    电压 vol
    相位 phase
*/
void Show_Parameter(void)
{
    //Area1_Y_Stop
    LCD_ShowString(5,Area1_Y_Stop - Size * 1.5,200,1,Size,"Fre");
    LCD_ShowString(5,Area1_Y_Stop - Size * 2.5,200,1,Size,"Vol");
    LCD_ShowString(5,Area1_Y_Stop - Size * 3.5,200,1,Size,"Pha");
    
    //Area1_Y_Stop
    LCD_ShowString(5,Area2_Y_Stop - Size * 1.5,200,1,Size,"Fre");
    LCD_ShowString(5,Area2_Y_Stop - Size * 2.5,200,1,Size,"Vol");
    LCD_ShowString(5,Area2_Y_Stop - Size * 3.5,200,1,Size,"Pha");
    
    //Area1_Y_Stop
    LCD_ShowString(5 + 4 * Size,Area1_Y_Stop - Size * 1.5,200,1,Size,"1000.00");    //0 fre
    LCD_ShowString(5 + 4 * Size,Area1_Y_Stop - Size * 2.5,200,1,Size,"3.30000");    //1 vol
    LCD_ShowString(5 + 4 * Size,Area1_Y_Stop - Size * 3.5,200,1,Size,"0.00000");    //2 pha
    
    //Area1_Y_Stop
    LCD_ShowString(5 + 4 * Size,Area2_Y_Stop - Size * 1.5,200,1,Size,"1000.00");    //3 fre
    LCD_ShowString(5 + 4 * Size,Area2_Y_Stop - Size * 2.5,200,1,Size,"3.30000");    //4 vol
    LCD_ShowString(5 + 4 * Size,Area2_Y_Stop - Size * 3.5,200,1,Size,"0.00000");    //5 pha
}
/*
    第一个参数是DAC的选择
    第二个参数是选择的参数是什么 0_fre  1_vol  2_pha
*/
double Show_Write(u32 choice,u32 choice_parameter)
{
    //先获取写的位置
    u32 x = 5 + 4 * Size;
    u32 y = 0;
    switch(choice * 3 + choice_parameter)
    {
        case 0:{y = Area1_Y_Stop - Size * 1.5;break;}   //Fre 0
        case 1:{y = Area1_Y_Stop - Size * 2.5;break;}   //Vol 0
        case 2:{y = Area1_Y_Stop - Size * 3.5;break;}   //Pha 0
        case 3:{y = Area2_Y_Stop - Size * 1.5;break;}   //Fre 1
        case 4:{y = Area2_Y_Stop - Size * 2.5;break;}   //Vol 1
        case 5:{y = Area2_Y_Stop - Size * 3.5;break;}   //Pha 1
    }
    //开始写入数据
    double number = Get_Double_KeyBoard_Position(x,y);
    switch(choice_parameter)
    {
        case 0:{    //fre
            number = Judge_Fre(number);
            break;
        }
        case 1:{    //vol
            number = Judge_Vol(number);
            break;
        }
        case 2:{    //pha
            number = Judge_Pha(number);
            break;
        }
    }
    Printf_Position(x,y,"%lf     ",number);    //show展示数字
    return number;
}
  

void Show_Choice_Open(u32 choice, u32 if_open)
{

    switch (choice)
    {
        case 0:{
            u32 width = Area1_X_Stop - Area1_X_Start;
            u32 height = Area1_Y_Stop - Area1_Y_Start;
            LCD_DrawRectangle(  width * 0.7 + Area1_X_Start,height * 0.7 + Area1_Y_Start,
                                width * 0.8 + Area1_X_Start,height * 0.8 + Area1_Y_Start);
            if(if_open)
            {
                LCD_Fill(   width * 0.7 + Area1_X_Start + 1,height * 0.7 + Area1_Y_Start + 1,
                            width * 0.8 + Area1_X_Start - 1,height * 0.8 + Area1_Y_Start - 1,RED);
            }
            else
            {
                 LCD_Fill(  width * 0.7 + Area1_X_Start + 1,height * 0.7 + Area1_Y_Start + 1,
                            width * 0.8 + Area1_X_Start - 1,height * 0.8 + Area1_Y_Start - 1,WHITE);
            }
            break;
        }
        case 1:{
            u32 width = Area2_X_Stop - Area2_X_Start;
            u32 height = Area2_Y_Stop - Area2_Y_Start;
            LCD_DrawRectangle(  width * 0.7 + Area2_X_Start,height * 0.7 + Area2_Y_Start,
                                width * 0.8 + Area2_X_Start,height * 0.8 + Area2_Y_Start);
            if(if_open)
            {
                LCD_Fill(   width * 0.7 + Area2_X_Start + 1,height * 0.7 + Area2_Y_Start + 1,
                            width * 0.8 + Area2_X_Start - 1,height * 0.8 + Area2_Y_Start - 1,RED);
            }
            else
            {
                LCD_Fill(   width * 0.7 + Area2_X_Start + 1,height * 0.7 + Area2_Y_Start + 1,
                            width * 0.8 + Area2_X_Start - 1,height * 0.8 + Area2_Y_Start - 1,WHITE);
            }
            break;
        }
    }
}


















