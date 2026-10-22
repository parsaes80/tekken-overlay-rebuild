===== 0x18006d8c0

void FUN_18006d8c0(char *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  byte *pbVar1;
  char cVar2;
  char cVar3;
  ulonglong uVar4;
  float *pfVar5;
  ulonglong uVar6;
  longlong lVar7;
  byte *pbVar8;
  char **ppcVar9;
  undefined8 uVar10;
  float fVar11;
  char *local_40;
  char local_31;
  undefined8 local_30;
  
  local_30 = 0xfffffffffffffffe;
  ppcVar9 = (char **)(param_1 + 0x20);
  if (*(ulonglong *)(param_1 + 0x40) < 0x10) {
    uVar4 = FUN_1800d0760((byte *)(param_1 + 0x28),(byte *)ppcVar9);
    cVar2 = (char)uVar4;
  }
  else {
    uVar4 = FUN_1800d0760(*(byte **)(param_1 + 0x28),(byte *)ppcVar9);
    cVar2 = (char)uVar4;
  }
  if (cVar2 != '\0') {
    cVar2 = *param_1;
    cVar3 = param_1[0x20];
    *param_1 = cVar3;
    if (cVar2 != cVar3) {
      if (cVar3 == '\0') {
        lVar7 = *(longlong *)(param_1 + 0x18);
      }
      else {
        lVar7 = *(longlong *)(param_1 + 0x10);
      }
      FUN_18007d3f0(lVar7,&local_40);
    }
    local_40 = &local_31;
    ppcVar9 = &local_40;
    local_31 = cVar3;
    FUN_18007d3f0(*(longlong *)(param_1 + 8),ppcVar9);
  }
  cVar2 = *param_1;
  local_31 = cVar2;
  if (cVar2 == '\0') {
    ppcVar9 = (char **)CONCAT71((int7)((ulonglong)ppcVar9 >> 8),1);
    FUN_1800c3d80(4,'\x01');
    pfVar5 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar5 * 0.5);
  }
  FUN_1800cee10("Tekken Overlay UI Font Size",(longlong)ppcVar9,param_3,param_4);
  FUN_1800c6050(0.0,-1.0);
  uVar4 = DAT_180171898;
  pbVar1 = DAT_180171880;
  FUN_1800cee10("(?)",(longlong)ppcVar9,param_3,param_4);
  uVar6 = FUN_1800b1720(0);
  if ((char)uVar6 != '\0') {
    pbVar8 = (byte *)&DAT_180171880;
    if (0xf < uVar4) {
      pbVar8 = pbVar1;
    }
    FUN_1800c6490();
    fVar11 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar11 * 35.0);
    uVar10 = 0;
    FUN_1800cee00(pbVar8,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar8,uVar10,param_3,param_4);
  }
  lVar7 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar7 == 0) {
    lVar7 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  FUN_1800c6180(*(float *)(lVar7 + 0x14) * 6.0);
  FUN_1800da360((byte *)"##DefaultFontSizeInputInt",(double *)(param_1 + 0x50),1,100,0);
  FUN_1800c61e0();
  FUN_1800c6050(0.0,-1.0);
  FUN_1800c4920(param_1);
  local_40 = (char *)0x0;
  cVar3 = FUN_1800cfa40((byte *)"Apply",&local_40);
  if (cVar3 != '\0') {
    FUN_180019420(*(longlong *)(param_1 + 0x58),*(undefined4 *)(param_1 + 0x50));
  }
  FUN_1800c4a00();
  if (cVar2 == '\0') {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  return;
}


