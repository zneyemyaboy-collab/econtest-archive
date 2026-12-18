#ifndef __KEY_H__
#define __KEY_H__

typedef unsigned char uchar;

enum KEY_STATE{KEY_DOWN,KEY_UP,KEY_UNKOWN};
enum KEY_NUM{KEY1,KEY2,KEY3,KEY4};

/*获取按键状态
@key_num:指定获取哪个按键的状态
retval:按键的状态
*/
int key_get_value(int key_num);

 /*毫秒延时函数*/
void delay_ms(int n);

#endif
