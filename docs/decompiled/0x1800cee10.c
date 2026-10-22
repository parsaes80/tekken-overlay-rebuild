===== 0x1800cee10

void FUN_1800cee10(char *param_1,longlong param_2,undefined8 param_3,undefined8 param_4)

{
  code *pcVar1;
  longlong lVar2;
  longlong local_res10;
  undefined8 local_res18;
  undefined8 local_res20;
  undefined1 auStack_48 [40];
  longlong *local_20;
  byte *local_18;
  byte *local_10;
  ulonglong local_8;
  
  lVar2 = DAT_18018bc60;
  local_8 = DAT_180166c40 ^ (ulonglong)auStack_48;
  local_20 = &local_res10;
  *(undefined1 *)(*(longlong *)(DAT_18018bc60 + 0x4008) + 0xc0) = 1;
  local_res10 = param_2;
  local_res18 = param_3;
  local_res20 = param_4;
  if (*(char *)(*(longlong *)(lVar2 + 0x4008) + 0xc3) == '\0') {
    FUN_1800a7490((longlong *)&local_10,(longlong *)&local_18,param_1,local_20);
    FUN_1800ce8e0(local_10,local_18,1);
  }
  if (DAT_180166c40 == (local_8 ^ (ulonglong)auStack_48)) {
    return;
  }
  FUN_18011a9e0(local_8 ^ (ulonglong)auStack_48);
  pcVar1 = (code *)swi(3);
  (*pcVar1)();
  return;
}


