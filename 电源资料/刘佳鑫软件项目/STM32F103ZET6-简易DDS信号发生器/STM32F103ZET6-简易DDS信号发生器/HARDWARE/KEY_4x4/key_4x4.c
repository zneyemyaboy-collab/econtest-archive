#include "key_4x4.h"

// 初始化4x4按键
void Init_Key_4x4(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    // 使能时钟，等待就绪
    ROW1_CLK_ENABLE();
    ROW2_CLK_ENABLE();
    ROW3_CLK_ENABLE();
    ROW4_CLK_ENABLE();
    
    COL1_CLK_ENABLE();
    COL2_CLK_ENABLE();
    COL3_CLK_ENABLE();
    COL4_CLK_ENABLE();

    // 推挽输出模式，默认输出高电平
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;    /* 推挽输出 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   /* 高速 */
    
    GPIO_InitStructure.GPIO_Pin = ROW1_Pin; /* 引脚 */
    GPIO_Init(ROW1_Port_Base, &GPIO_InitStructure);           
    
    GPIO_InitStructure.GPIO_Pin = ROW2_Pin; /* 引脚 */
    GPIO_Init(ROW2_Port_Base, &GPIO_InitStructure); 
    
    GPIO_InitStructure.GPIO_Pin = ROW3_Pin; /* 引脚 */
    GPIO_Init(ROW3_Port_Base, &GPIO_InitStructure);     
    
    GPIO_InitStructure.GPIO_Pin = ROW4_Pin; /* 引脚 */
    GPIO_Init(ROW4_Port_Base, &GPIO_InitStructure);     
    
    ROW1_SET();
    
    ROW2_SET();
    
    ROW3_SET();
    
    ROW4_SET();

    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;      
  
    GPIO_InitStructure.GPIO_Pin = COL1_Pin; /* 引脚 */
    GPIO_Init(COL1_Port_Base, &GPIO_InitStructure);           /* 初始化LED引脚 */
    
    GPIO_InitStructure.GPIO_Pin = COL2_Pin; /* 引脚 */
    GPIO_Init(COL2_Port_Base, &GPIO_InitStructure);           /* 初始化LED引脚 */
    
    GPIO_InitStructure.GPIO_Pin = COL3_Pin; /* 引脚 */
    GPIO_Init(COL3_Port_Base, &GPIO_InitStructure);           /* 初始化LED引脚 */
    
    GPIO_InitStructure.GPIO_Pin = COL4_Pin; /* 引脚 */
    GPIO_Init(COL4_Port_Base, &GPIO_InitStructure);           /* 初始化LED引脚 */
    
}

uint32_t Read_KeyBoard( void )
{
    uint32_t key_val = KEY_NULL;

    // 拉低行,列为低则选中,以此类推
    ROW1_RESET();
    delay_us(1);
    if( !COL1_READ() )
        return KEY_NUM1;
    else if( !COL2_READ() )
        return KEY_NUM2;
    else if( !COL3_READ() )
        return KEY_NUM3;
    else if( !COL4_READ() )
        return KEY_A;
    ROW1_SET();

    ROW2_RESET();
    delay_us(1);
    if( !COL1_READ() )
        key_val = KEY_NUM4;
    else if( !COL2_READ() )
        key_val = KEY_NUM5;
    else if( !COL3_READ() )
        key_val = KEY_NUM6;
    else if( !COL4_READ() )
        key_val = KEY_B;
    ROW2_SET();

    ROW3_RESET();
    delay_us(1);
    if( !COL1_READ() )
        key_val = KEY_NUM7;
    else if( !COL2_READ() )
        key_val = KEY_NUM8;
    else if( !COL3_READ() )
        key_val = KEY_NUM9;
    else if( !COL4_READ() )
        key_val = KEY_C;
    ROW3_SET();

    ROW4_RESET();
    delay_us(1);
    if( !COL1_READ() )
        key_val = KEY_STAR;
    else if( !COL2_READ() )
        key_val = KEY_NUM0;
    else if( !COL3_READ() )
        key_val = KEY_HASH;
    else if( !COL4_READ() )
        key_val = KEY_D;
    ROW4_SET();

    return key_val;
}

int Get_A_Num_4x4(void)
{
    uint32_t number = Read_KeyBoard();
    if(number != KEY_NULL)
    {
        switch(number)
        {
            case KEY_NUM1:{number = 1;  break;}
            case KEY_NUM2:{number = 2;  break;}
            case KEY_NUM3:{number = 3;  break;}
            case KEY_A:{number = 'A';   break;}
               
            case KEY_NUM4:{number = 4;  break;}
            case KEY_NUM5:{number = 5;  break;}
            case KEY_NUM6:{number = 6;  break;}
            case KEY_B:{number = 'B';   break;}
               
            case KEY_NUM7:{number = 7;  break;}
            case KEY_NUM8:{number = 8;  break;}
            case KEY_NUM9:{number = 9;  break;}
            case KEY_C:{number = 'C';   break;}
               
            case KEY_STAR:{number = '*';break;}
            case KEY_NUM0:{number = 0;  break;}
            case KEY_HASH:{number = '#';break;}
            case KEY_D:{number = 'D';   break;}
        }
        delay_ms(300);  //因为有有效的输入，所以需要进行延时防止误触
        return number;
    }
    return -1;
}

double Get_Double_KeyBoard(void)
{
    double number = 0;   //返回的数据
    int num = 0;        //记录按下的数据
    int flag = 1;       //小数点标志位
    int flag_num = 1;  //小数点余数
    while(1)
    {
        Printf(8,"%lf  ",number);    //show展示数字
        num = Get_A_Num_4x4();
        if(num == -1){continue;}    //判断是否有效
        else if(num == 'D'|num == 'C'|num == 'B'|num == 'A'){break;}
        else
        {
            if(num == '*'){flag = 0;continue;}
            if(num == '#'){
                num=number*flag_num;
                num/=10;
                if(flag_num != 1){flag_num /= 10;if(flag_num == 1){flag = 1;}}
                number=((double)num)/flag_num;
                continue;
            }
            if(flag == 0){flag_num*=10;}
            else{number*=10;}
            number *= flag_num;
            number += num;
            number /= flag_num;
        }
    }
    Printf(8,"");    //show展示数字
    return number;
}

double Get_Double_KeyBoard_Position(u32 x,u32 y)
{
    double number = 0;   //返回的数据
    int num = 0;        //记录按下的数据
    int flag = 1;       //小数点标志位
    int flag_num = 1;  //小数点余数
    while(1)
    {
        Printf_Position(x,y,"%lf  ",number);    //show展示数字
        num = Get_A_Num_4x4();
        if(num == -1){continue;}    //判断是否有效
        else if(num == 'D'|num == 'C'|num == 'B'|num == 'A'){break;}
        else
        {
            if(num == '*'){flag = 0;continue;}
            if(num == '#'){
                num=number*flag_num;
                num/=10;
                if(flag_num != 1){flag_num /= 10;if(flag_num == 1){flag = 1;}}
                number=((double)num)/flag_num;
                continue;
            }
            if(flag == 0){flag_num*=10;}
            else{number*=10;}
            number *= flag_num;
            number += num;
            number /= flag_num;
        }
    }
    Printf_Position(x,y,"           ");    //show展示数字
    return number;
}


