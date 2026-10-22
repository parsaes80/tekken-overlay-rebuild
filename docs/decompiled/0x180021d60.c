===== 0x180021d60

void FUN_180021d60(undefined8 *param_1,undefined8 param_2,longlong param_3,ulonglong param_4)

{
  code *pcVar1;
  void *pvVar2;
  byte *pbVar3;
  byte *pbVar4;
  longlong lVar5;
  float *pfVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  void *_Memory;
  byte *pbVar9;
  byte *pbVar10;
  undefined8 uVar11;
  double *pdVar12;
  undefined8 *puVar13;
  undefined8 *puVar14;
  float fVar15;
  undefined8 local_58;
  undefined7 local_50;
  undefined1 uStack_49;
  longlong local_48;
  ulonglong local_40;
  byte local_31;
  undefined8 local_30;
  
  local_30 = 0xfffffffffffffffe;
  FUN_1800d0760((byte *)0x180135e88,(byte *)(param_1 + 4));
  lVar5 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar5 == 0) {
    lVar5 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  FUN_1800c6180(*(float *)(lVar5 + 0x14) * 4.0);
  local_31 = *(byte *)(param_1 + 4);
  if (local_31 == 0) {
    FUN_1800c3d80(4,'\x01');
    pfVar6 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar6 * 0.5);
  }
  pbVar9 = (byte *)((longlong)param_1 + 0x21);
  pbVar10 = pbVar9;
  uVar7 = FUN_1800d0760((byte *)"Black bars fix",pbVar9);
  if ((char)uVar7 != '\0') {
    uVar11 = *param_1;
    if (DAT_18016e5b0 == 0) {
      local_48 = 0xf;
      local_40 = 0xf;
      local_58._0_7_ = 0x436172656d6143;
      local_58._7_1_ = 0x6f;
      local_50 = 0x746e656e6f706d;
      uStack_49 = 0;
      DAT_18016e5b0 = FUN_180076230(&local_58);
      if (0xf < local_40) {
        pvVar2 = (void *)CONCAT17(local_58._7_1_,(undefined7)local_58);
        _Memory = pvVar2;
        if ((0xfff < local_40 + 1) &&
           (_Memory = *(void **)((longlong)pvVar2 + -8),
           0x1f < (ulonglong)((longlong)pvVar2 + (-8 - (longlong)_Memory)))) goto LAB_18002218c;
        free(_Memory);
      }
    }
    pbVar10 = (byte *)&local_58;
    param_3 = DAT_18016e5b0;
    FUN_180018fe0(uVar11,(longlong *)pbVar10,DAT_18016e5b0);
    puVar13 = (undefined8 *)CONCAT17(local_58._7_1_,(undefined7)local_58);
    puVar14 = (undefined8 *)CONCAT17(uStack_49,local_50);
    if (puVar13 != puVar14) {
      do {
        pbVar10 = (byte *)(ulonglong)(*pbVar9 ^ 1);
        FUN_180073420((longlong *)*puVar13,*pbVar9 ^ 1);
        puVar13 = puVar13 + 1;
      } while (puVar13 != puVar14);
      puVar13 = (undefined8 *)CONCAT17(local_58._7_1_,(undefined7)local_58);
    }
    if (puVar13 != (undefined8 *)0x0) {
      pbVar10 = (byte *)(local_48 - (longlong)puVar13);
      puVar14 = puVar13;
      if ((byte *)0xfff < pbVar10) {
        puVar14 = (undefined8 *)puVar13[-1];
        if (0x1f < (ulonglong)((longlong)puVar13 + (-8 - (longlong)puVar14))) goto LAB_18002218c;
        pbVar10 = pbVar10 + 0x27;
      }
      free(puVar14);
    }
  }
  FUN_1800c6050(0.0,-1.0);
  uVar7 = DAT_18016e4d8;
  pbVar9 = DAT_18016e4c0;
  FUN_1800cee10("(?)",(longlong)pbVar10,param_3,param_4);
  uVar8 = FUN_1800b1720(0);
  if ((char)uVar8 != '\0') {
    pbVar10 = (byte *)&DAT_18016e4c0;
    if (0xf < uVar7) {
      pbVar10 = pbVar9;
    }
    FUN_1800c6490();
    fVar15 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar15 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar10,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar10,uVar11,param_3,param_4);
  }
  pbVar9 = (byte *)((longlong)param_1 + 0x22);
  pbVar10 = pbVar9;
  uVar7 = FUN_1800d0760((byte *)"Preserve Y FOV",pbVar9);
  if ((char)uVar7 != '\0') {
    pbVar10 = (byte *)&local_58;
    FUN_1800222e0(*param_1,(longlong *)pbVar10);
    pbVar3 = (byte *)CONCAT17(local_58._7_1_,(undefined7)local_58);
    pbVar4 = pbVar3;
    while (pbVar4 != (byte *)CONCAT17(uStack_49,local_50)) {
      param_3 = *(longlong *)pbVar4;
      param_4 = (ulonglong)(*pbVar9 ^ 1);
      *(byte *)(param_3 + 0xb8) = *pbVar9 ^ 1;
      pbVar10 = pbVar4 + 8;
      pbVar4 = pbVar10;
    }
    if (pbVar3 != (byte *)0x0) {
      pbVar10 = (byte *)(local_48 - (longlong)pbVar3);
      pbVar9 = pbVar3;
      if ((byte *)0xfff < pbVar10) {
        pbVar9 = *(byte **)(pbVar3 + -8);
        if ((byte *)0x1f < pbVar3 + (-8 - (longlong)pbVar9)) {
LAB_18002218c:
                    /* WARNING: Does not return */
          pcVar1 = (code *)invalidInstructionException();
          (*pcVar1)();
        }
        pbVar10 = pbVar10 + 0x27;
      }
      free(pbVar9);
    }
  }
  FUN_1800c6050(0.0,-1.0);
  uVar7 = DAT_18016e4f8;
  pbVar9 = DAT_18016e4e0;
  FUN_1800cee10("(?)",(longlong)pbVar10,param_3,param_4);
  uVar8 = FUN_1800b1720(0);
  if ((char)uVar8 != '\0') {
    pbVar10 = (byte *)&DAT_18016e4e0;
    if (0xf < uVar7) {
      pbVar10 = pbVar9;
    }
    FUN_1800c6490();
    fVar15 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar15 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar10,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar10,uVar11,param_3,param_4);
  }
  FUN_1800da2d0((byte *)0x1801361ca,(double *)((longlong)param_1 + 0x24),0.0,0.0,(byte *)0x1801356ad
                ,0);
  pdVar12 = (double *)(param_1 + 5);
  FUN_1800da2d0((byte *)"Camera Aspect Ratio",pdVar12,0.0,0.0,(byte *)0x1801356ad,0);
  FUN_1800c6050(0.0,-1.0);
  uVar7 = DAT_18016e518;
  pbVar9 = DAT_18016e500;
  FUN_1800cee10("(?)",(longlong)pdVar12,param_3,param_4);
  uVar8 = FUN_1800b1720(0);
  if ((char)uVar8 != '\0') {
    pbVar10 = (byte *)&DAT_18016e500;
    if (0xf < uVar7) {
      pbVar10 = pbVar9;
    }
    FUN_1800c6490();
    fVar15 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar15 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar10,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar10,uVar11,param_3,param_4);
  }
  if (local_31 == 0) {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  FUN_1800c61e0();
  return;
}


