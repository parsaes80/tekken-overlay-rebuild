===== 0x180078b90

undefined1 * FUN_180078b90(undefined1 *param_1,undefined8 *param_2,undefined8 param_3)

{
  char *_Str;
  ulonglong uVar1;
  size_t _Size;
  undefined1 *puVar2;
  
  *param_1 = 0;
  *(undefined8 *)(param_1 + 8) = 0;
  *(undefined8 *)(param_1 + 0x10) = 0;
  *(undefined8 *)(param_1 + 0x18) = 0;
  *(undefined8 *)(param_1 + 0x20) = 0;
  *(undefined8 *)(param_1 + 0x28) = 0xf;
  *(undefined4 *)(param_1 + 0x30) = 0;
  param_1[0x36] = 0;
  _Str = *(char **)*param_2;
  _Size = strlen(_Str);
  if (_Size < 0x10) {
    *(size_t *)(param_1 + 0x20) = _Size;
    memmove(param_1 + 0x10,_Str,_Size);
    param_1[_Size + 0x10] = 0;
    uVar1 = *(ulonglong *)(param_1 + 0x28);
  }
  else {
    FUN_180009d50((longlong *)(param_1 + 0x10),_Size,param_3,_Str);
    uVar1 = *(ulonglong *)(param_1 + 0x28);
  }
  puVar2 = param_1 + 0x10;
  if (0xf < uVar1) {
    puVar2 = *(undefined1 **)(param_1 + 0x10);
  }
  *(undefined1 **)(param_1 + 8) = puVar2;
  return param_1;
}


