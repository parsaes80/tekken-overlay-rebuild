===== 0x1800582a0

void FUN_1800582a0(longlong param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  char cVar1;
  char cVar2;
  ulonglong uVar3;
  float *pfVar4;
  longlong lVar5;
  undefined1 *puVar6;
  char **ppcVar7;
  char *local_30;
  undefined1 local_24;
  undefined1 local_23;
  char local_22;
  char local_21;
  undefined8 local_20;
  
  local_20 = 0xfffffffffffffffe;
  ppcVar7 = (char **)(param_1 + 0x50);
  if (*(ulonglong *)(param_1 + 0x70) < 0x10) {
    uVar3 = FUN_1800d0760((byte *)(param_1 + 0x58),(byte *)ppcVar7);
    cVar1 = (char)uVar3;
  }
  else {
    uVar3 = FUN_1800d0760(*(byte **)(param_1 + 0x58),(byte *)ppcVar7);
    cVar1 = (char)uVar3;
  }
  if (cVar1 != '\0') {
    cVar1 = *(char *)(param_1 + 0x30);
    cVar2 = *(char *)(param_1 + 0x50);
    *(char *)(param_1 + 0x30) = cVar2;
    if (cVar1 != cVar2) {
      if (cVar2 == '\0') {
        lVar5 = *(longlong *)(param_1 + 0x48);
        puVar6 = &local_24;
      }
      else {
        lVar5 = *(longlong *)(param_1 + 0x40);
        puVar6 = &local_23;
      }
      FUN_18007d3f0(lVar5,puVar6);
    }
    local_30 = &local_22;
    ppcVar7 = &local_30;
    local_22 = cVar2;
    FUN_18007d3f0(*(longlong *)(param_1 + 0x38),ppcVar7);
  }
  cVar1 = *(char *)(param_1 + 0x30);
  local_21 = cVar1;
  if (cVar1 == '\0') {
    ppcVar7 = (char **)CONCAT71((int7)((ulonglong)ppcVar7 >> 8),1);
    FUN_1800c3d80(4,'\x01');
    pfVar4 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar4 * 0.5);
  }
  FUN_1800cee10("Input Lag: ",(longlong)ppcVar7,param_3,param_4);
  FUN_1800c6050(0.0,0.0);
  lVar5 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar5 == 0) {
    lVar5 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  FUN_1800c6180(*(float *)(lVar5 + 0x14) * 4.0);
  cVar2 = FUN_1800da360((byte *)"##InputLag",(double *)(param_1 + 0x80),0,0,0);
  if (cVar2 != '\0') {
    *(undefined4 *)(*(longlong *)(param_1 + 0x20) + 0x28) = *(undefined4 *)(param_1 + 0x80);
  }
  FUN_1800c61e0();
  if (cVar1 == '\0') {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  return;
}


