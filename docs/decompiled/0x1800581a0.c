===== 0x1800581a0

void FUN_1800581a0(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  byte *pbVar1;
  undefined *puVar2;
  
  pbVar1 = *(byte **)(param_1 + 0x10);
  if (0xf < *(ulonglong *)(pbVar1 + 0x18)) {
    pbVar1 = *(byte **)pbVar1;
  }
  puVar2 = &DAT_180122f98;
  FUN_180058480((byte *)"Network Lag",pbVar1,(float *)&DAT_180122f98,param_4);
  FUN_1800582a0(*(longlong *)(param_1 + 0x10),pbVar1,puVar2,param_4);
  FUN_180058810();
  pbVar1 = *(byte **)(param_1 + 0x30);
  if (0xf < *(ulonglong *)(pbVar1 + 0x18)) {
    pbVar1 = *(byte **)pbVar1;
  }
  FUN_180058480((byte *)"Console",pbVar1,(float *)&DAT_180122f98,param_4);
  FUN_1800778c0(*(longlong *)(param_1 + 0x30));
  FUN_180058810();
  return;
}


