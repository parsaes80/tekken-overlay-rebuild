===== 0x180058480

void FUN_180058480(byte *param_1,byte *param_2,float *param_3,undefined8 param_4)

{
  code *pcVar1;
  longlong lVar2;
  ulonglong uVar3;
  void *pvVar4;
  int iVar5;
  undefined8 uVar6;
  int iVar7;
  float *pfVar8;
  float fVar9;
  float fVar10;
  float fVar11;
  undefined1 auStack_b8 [40];
  float local_90;
  float local_8c;
  undefined8 local_88;
  ulonglong local_80;
  undefined8 local_78;
  ulonglong local_70;
  
  local_70 = DAT_180166c40 ^ (ulonglong)auStack_b8;
  pfVar8 = param_3;
  FUN_1800c6330();
  FUN_1800c6100(&local_78);
  lVar2 = FUN_1800a8940();
  fVar11 = *(float *)(lVar2 + 0x50);
  local_80 = 0;
  FUN_1800a90b0(0xb,&local_80);
  local_80 = 0;
  FUN_1800a90b0(0xe,&local_80);
  fVar9 = FUN_1800c62b0();
  FUN_1800c6330();
  fVar10 = *param_3;
  if (*param_3 < 0.0) {
    FUN_1800c1120(&local_80);
    fVar10 = (float)local_80;
  }
  local_80 = (ulonglong)(uint)fVar10;
  FUN_1800d0fb0((float *)&local_80);
  local_80 = (ulonglong)(uint)(fVar9 * 0.5);
  FUN_1800d0fb0((float *)&local_80);
  FUN_1800c6050(0.0,0.0);
  FUN_1800c6330();
  local_80 = (ulonglong)(uint)(fVar9 * 0.5);
  FUN_1800d0fb0((float *)&local_80);
  FUN_1800c6050(0.0,0.0);
  lVar2 = 0;
  FUN_1800cee00(param_1,(byte *)0x0);
  FUN_1800c0930(&local_80);
  if (param_2 != (byte *)0x0) {
    FUN_1800c6050(0.0,4.0);
    FUN_1800cee10("(?)",lVar2,pfVar8,param_4);
    uVar3 = FUN_1800b1720(0);
    if ((char)uVar3 != '\0') {
      FUN_1800c6490();
      fVar10 = (float)FUN_1800c4070();
      FUN_1800c3ef0(fVar10 * 35.0);
      uVar6 = 0;
      FUN_1800cee00(param_2,(byte *)0x0);
      FUN_1800c3f40();
      thunk_FUN_1800bfaa0(param_2,uVar6,pfVar8,param_4);
    }
  }
  FUN_1800c0950(&local_88);
  FUN_1800c6050(0.0,0.0);
  local_8c = fVar11 + fVar9;
  local_90 = 0.0;
  FUN_1800d0fb0(&local_90);
  FUN_1800c6330();
  FUN_1800a9150(2);
  lVar2 = DAT_18018bc60;
  *(undefined1 *)(*(longlong *)(DAT_18018bc60 + 0x4008) + 0xc0) = 1;
  fVar11 = fVar9 * -0.5;
  *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x260) =
       *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x260) + fVar11;
  *(undefined1 *)(*(longlong *)(lVar2 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x230) =
       *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x230) + fVar11;
  *(undefined1 *)(*(longlong *)(lVar2 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x210) =
       fVar11 + *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x210);
  *(undefined1 *)(*(longlong *)(lVar2 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x30) =
       *(float *)(*(longlong *)(lVar2 + 0x4008) + 0x30) - fVar9;
  fVar11 = FUN_1800c6230();
  FUN_1800c6180((float)(~-(uint)(fVar11 - fVar9 <= 0.0) & (uint)(fVar11 - fVar9)));
  uVar3 = local_80;
  iVar7 = DAT_18016e954;
  pvVar4 = DAT_18016e958;
  if (DAT_18016e950 == DAT_18016e954) {
    if (DAT_18016e950 == 0) {
      iVar5 = 8;
    }
    else {
      iVar5 = DAT_18016e950 / 2 + DAT_18016e950;
    }
    iVar7 = DAT_18016e950 + 1;
    if (DAT_18016e950 + 1 < iVar5) {
      iVar7 = iVar5;
    }
    pvVar4 = (void *)FUN_1800a6f50((longlong)iVar7 << 4);
    if (DAT_18016e958 != (void *)0x0) {
      memcpy(pvVar4,DAT_18016e958,(longlong)DAT_18016e950 << 4);
      FUN_1800a71e0((longlong)DAT_18016e958);
    }
  }
  DAT_18016e958 = pvVar4;
  DAT_18016e954 = iVar7;
  pvVar4 = DAT_18016e958;
  lVar2 = (longlong)DAT_18016e950;
  *(ulonglong *)((longlong)DAT_18016e958 + lVar2 * 0x10) = uVar3;
  *(undefined8 *)((longlong)pvVar4 + lVar2 * 0x10 + 8) = local_88;
  DAT_18016e950 = DAT_18016e950 + 1;
  if (DAT_180166c40 != (local_70 ^ (ulonglong)auStack_b8)) {
    FUN_18011a9e0(local_70 ^ (ulonglong)auStack_b8);
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  return;
}


