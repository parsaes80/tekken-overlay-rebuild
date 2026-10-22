===== 0x18007bc20

void FUN_18007bc20(longlong *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  char cVar1;
  char cVar2;
  longlong lVar3;
  byte *pbVar4;
  ulonglong uVar5;
  ulonglong uVar6;
  byte *pbVar7;
  longlong lVar8;
  char **ppcVar9;
  undefined8 uVar10;
  float fVar11;
  char local_29;
  char *local_28;
  
  ppcVar9 = (char **)(param_1 + 2);
  uVar5 = FUN_1800d0760((byte *)"Simplified Stages",(byte *)ppcVar9);
  if ((char)uVar5 != '\0') {
    cVar2 = (char)param_1[2];
    lVar3 = *param_1;
    cVar1 = *(char *)(lVar3 + 0x28);
    *(char *)(lVar3 + 0x28) = cVar2;
    if (cVar1 != cVar2) {
      if (cVar2 == '\0') {
        lVar8 = *(longlong *)(lVar3 + 0x40);
      }
      else {
        lVar8 = *(longlong *)(lVar3 + 0x38);
      }
      FUN_18007d3f0(lVar8,&local_28);
    }
    local_28 = &local_29;
    ppcVar9 = &local_28;
    local_29 = cVar2;
    FUN_18007d3f0(*(longlong *)(lVar3 + 0x30),ppcVar9);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar4 = (byte *)param_1[3];
  uVar5 = param_1[6];
  FUN_1800cee10("(?)",(longlong)ppcVar9,param_3,param_4);
  uVar6 = FUN_1800b1720(0);
  if ((char)uVar6 != '\0') {
    pbVar7 = (byte *)(param_1 + 3);
    if (0xf < uVar5) {
      pbVar7 = pbVar4;
    }
    FUN_1800c6490();
    fVar11 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar11 * 35.0);
    uVar10 = 0;
    FUN_1800cee00(pbVar7,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar7,uVar10,param_3,param_4);
  }
  ppcVar9 = (char **)((longlong)param_1 + 0x11);
  uVar5 = FUN_1800d0760((byte *)"Replace All Materials With Default Material",(byte *)ppcVar9);
  if ((char)uVar5 != '\0') {
    cVar2 = *(char *)((longlong)param_1 + 0x11);
    lVar3 = *param_1;
    cVar1 = *(char *)(lVar3 + 0x48);
    *(char *)(lVar3 + 0x48) = cVar2;
    if (cVar1 != cVar2) {
      if (cVar2 == '\0') {
        lVar8 = *(longlong *)(lVar3 + 0x60);
      }
      else {
        lVar8 = *(longlong *)(lVar3 + 0x58);
      }
      FUN_18007d3f0(lVar8,&local_28);
    }
    local_28 = &local_29;
    ppcVar9 = &local_28;
    local_29 = cVar2;
    FUN_18007d3f0(*(longlong *)(lVar3 + 0x50),ppcVar9);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar4 = (byte *)param_1[7];
  uVar5 = param_1[10];
  FUN_1800cee10("(?)",(longlong)ppcVar9,param_3,param_4);
  uVar6 = FUN_1800b1720(0);
  if ((char)uVar6 != '\0') {
    pbVar7 = (byte *)(param_1 + 7);
    if (0xf < uVar5) {
      pbVar7 = pbVar4;
    }
    FUN_1800c6490();
    fVar11 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar11 * 35.0);
    uVar10 = 0;
    FUN_1800cee00(pbVar7,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar7,uVar10,param_3,param_4);
  }
  ppcVar9 = (char **)((longlong)param_1 + 0x14);
  uVar5 = FUN_1800d0760((byte *)"Disable Effects",(byte *)ppcVar9);
  if ((char)uVar5 != '\0') {
    cVar2 = *(char *)((longlong)param_1 + 0x14);
    lVar3 = *param_1;
    cVar1 = *(char *)(lVar3 + 0xa8);
    *(char *)(lVar3 + 0xa8) = cVar2;
    if (cVar1 != cVar2) {
      if (cVar2 == '\0') {
        lVar8 = *(longlong *)(lVar3 + 0xc0);
      }
      else {
        lVar8 = *(longlong *)(lVar3 + 0xb8);
      }
      FUN_18007d3f0(lVar8,&local_28);
    }
    local_28 = &local_29;
    ppcVar9 = &local_28;
    local_29 = cVar2;
    FUN_18007d3f0(*(longlong *)(lVar3 + 0xb0),ppcVar9);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar4 = (byte *)param_1[0x13];
  uVar5 = param_1[0x16];
  FUN_1800cee10("(?)",(longlong)ppcVar9,param_3,param_4);
  uVar6 = FUN_1800b1720(0);
  if ((char)uVar6 != '\0') {
    pbVar7 = (byte *)(param_1 + 0x13);
    if (0xf < uVar5) {
      pbVar7 = pbVar4;
    }
    FUN_1800c6490();
    fVar11 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar11 * 35.0);
    uVar10 = 0;
    FUN_1800cee00(pbVar7,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar7,uVar10,param_3,param_4);
  }
  return;
}


