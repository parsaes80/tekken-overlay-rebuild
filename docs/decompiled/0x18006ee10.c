===== 0x18006ee10

void FUN_18006ee10(byte *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  byte bVar1;
  byte bVar2;
  longlong lVar3;
  byte *pbVar4;
  char cVar5;
  ulonglong uVar6;
  ulonglong uVar7;
  longlong lVar8;
  byte *pbVar9;
  byte **ppbVar10;
  undefined1 *puVar11;
  undefined8 uVar12;
  float fVar13;
  byte local_23;
  undefined1 local_22;
  undefined1 local_21;
  byte *local_20;
  
  ppbVar10 = (byte **)(param_1 + 0x40);
  if (*(ulonglong *)(param_1 + 0x18) < 0x10) {
    uVar6 = FUN_1800d0760(param_1,(byte *)ppbVar10);
    cVar5 = (char)uVar6;
  }
  else {
    uVar6 = FUN_1800d0760(*(byte **)param_1,(byte *)ppbVar10);
    cVar5 = (char)uVar6;
  }
  if (cVar5 == '\0') {
    lVar3 = *(longlong *)(param_1 + 0x30);
  }
  else {
    bVar1 = param_1[0x40];
    lVar3 = *(longlong *)(param_1 + 0x48);
    bVar2 = *(byte *)(lVar3 + 8);
    *(byte *)(lVar3 + 8) = bVar1;
    if (bVar2 != bVar1) {
      if (bVar1 == 0) {
        lVar8 = *(longlong *)(lVar3 + 0x20);
        puVar11 = &local_21;
      }
      else {
        lVar8 = *(longlong *)(lVar3 + 0x18);
        puVar11 = &local_22;
      }
      FUN_18007d3f0(lVar8,puVar11);
    }
    local_20 = &local_23;
    ppbVar10 = &local_20;
    local_23 = bVar1;
    FUN_18007d3f0(*(longlong *)(lVar3 + 0x10),ppbVar10);
    lVar3 = *(longlong *)(param_1 + 0x30);
  }
  if (lVar3 != 0) {
    FUN_1800c6050(0.0,-1.0);
    pbVar4 = *(byte **)(param_1 + 0x20);
    uVar6 = *(ulonglong *)(param_1 + 0x38);
    FUN_1800cee10("(?)",(longlong)ppbVar10,param_3,param_4);
    uVar7 = FUN_1800b1720(0);
    if ((char)uVar7 != '\0') {
      pbVar9 = param_1 + 0x20;
      if (0xf < uVar6) {
        pbVar9 = pbVar4;
      }
      FUN_1800c6490();
      fVar13 = (float)FUN_1800c4070();
      FUN_1800c3ef0(fVar13 * 35.0);
      uVar12 = 0;
      FUN_1800cee00(pbVar9,(byte *)0x0);
      FUN_1800c3f40();
      thunk_FUN_1800bfaa0(pbVar9,uVar12,param_3,param_4);
    }
  }
  return;
}


