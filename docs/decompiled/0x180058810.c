===== 0x180058810

void FUN_180058810(void)

{
  undefined4 uVar1;
  undefined4 uVar2;
  code *pcVar3;
  uint uVar4;
  longlong lVar5;
  int *piVar6;
  undefined8 *puVar7;
  float fVar8;
  float fVar9;
  float fVar10;
  float fVar11;
  float fVar12;
  float fVar13;
  undefined1 auStackY_128 [32];
  float local_e8 [4];
  undefined8 local_d8;
  ulonglong local_d0;
  float local_c8;
  undefined4 local_c4;
  float local_c0;
  undefined4 local_bc;
  undefined8 local_b8;
  ulonglong local_b0;
  
  local_b0 = DAT_180166c40 ^ (ulonglong)auStackY_128;
  FUN_1800c61e0();
  lVar5 = FUN_1800a8940();
  fVar12 = *(float *)(lVar5 + 0x4c);
  fVar13 = *(float *)(lVar5 + 0x50);
  local_d0 = 0;
  FUN_1800a90b0(0xb,&local_d0);
  local_d0 = 0;
  FUN_1800a90b0(0xe,&local_d0);
  fVar8 = FUN_1800c62b0();
  FUN_1800c5d70();
  FUN_1800c5d70();
  FUN_1800c6050(0.0,0.0);
  fVar10 = fVar8 * 0.25 * 0.5;
  fVar11 = fVar8 * 1.0 * 0.5;
  local_d0 = (ulonglong)(uint)fVar11;
  FUN_1800d0fb0((float *)&local_d0);
  fVar9 = fVar8 * 0.5;
  local_d0 = (ulonglong)(uint)((fVar8 - fVar9) - fVar13) << 0x20;
  FUN_1800d0fb0((float *)&local_d0);
  FUN_1800c5d70();
  FUN_1800c0930(&local_b8);
  FUN_1800c0950((undefined8 *)&local_c0);
  lVar5 = (longlong)DAT_18016e950;
  DAT_18016e950 = DAT_18016e950 + -1;
  lVar5 = lVar5 * 0x10;
  uVar1 = *(undefined4 *)(DAT_18016e958 + -0xc + lVar5);
  uVar2 = *(undefined4 *)(DAT_18016e958 + -4 + lVar5);
  fVar13 = *(float *)(DAT_18016e958 + -8 + lVar5) + fVar12;
  local_c8 = local_c0 - fVar10;
  local_d0 = CONCAT44((float)((ulonglong)local_b8 >> 0x20) + fVar11,(float)local_b8 + fVar10);
  local_c4 = local_bc;
  fVar12 = *(float *)(DAT_18016e958 + -0x10 + lVar5) - fVar12;
  local_e8[1] = 3.4028235e+38;
  local_e8[0] = fVar12;
  local_d8 = 0xff7fffffff7fffff;
  FUN_1800becc0(&local_d8,local_e8,'\x01');
  piVar6 = (int *)FUN_1800c4040();
  puVar7 = (undefined8 *)FUN_1800a8a80(5);
  local_e8._0_8_ = *puVar7;
  local_e8._8_8_ = puVar7[1];
  uVar4 = FUN_1800a8030((undefined1 (*) [16])local_e8);
  FUN_18008a780(piVar6,&local_d0,(undefined8 *)&local_c8,uVar4,fVar10,0,1.0);
  FUN_1800bed20();
  local_e8[0] = 3.4028235e+38;
  local_e8[1] = 3.4028235e+38;
  local_d8 = CONCAT44(0xff7fffff,fVar13);
  FUN_1800becc0(&local_d8,local_e8,'\x01');
  piVar6 = (int *)FUN_1800c4040();
  puVar7 = (undefined8 *)FUN_1800a8a80(5);
  local_e8._0_8_ = *puVar7;
  local_e8._8_8_ = puVar7[1];
  uVar4 = FUN_1800a8030((undefined1 (*) [16])local_e8);
  FUN_18008a780(piVar6,&local_d0,(undefined8 *)&local_c8,uVar4,fVar10,0,1.0);
  FUN_1800bed20();
  local_e8[1] = (float)uVar1;
  local_e8[0] = fVar13;
  local_d8 = CONCAT44(0xff7fffff,fVar12);
  FUN_1800becc0(&local_d8,local_e8,'\x01');
  piVar6 = (int *)FUN_1800c4040();
  puVar7 = (undefined8 *)FUN_1800a8a80(5);
  local_e8._0_8_ = *puVar7;
  local_e8._8_8_ = puVar7[1];
  uVar4 = FUN_1800a8030((undefined1 (*) [16])local_e8);
  FUN_18008a780(piVar6,&local_d0,(undefined8 *)&local_c8,uVar4,fVar10,0,1.0);
  FUN_1800bed20();
  local_e8[1] = 3.4028235e+38;
  local_d8 = CONCAT44(uVar2,fVar12);
  FUN_1800becc0(&local_d8,local_e8,'\x01');
  piVar6 = (int *)FUN_1800c4040();
  puVar7 = (undefined8 *)FUN_1800a8a80(5);
  local_e8._0_8_ = *puVar7;
  local_e8._8_8_ = puVar7[1];
  uVar4 = FUN_1800a8030((undefined1 (*) [16])local_e8);
  FUN_18008a780(piVar6,&local_d0,(undefined8 *)&local_c8,uVar4,fVar10,0,1.0);
  FUN_1800bed20();
  FUN_1800a9150(2);
  lVar5 = DAT_18018bc60;
  *(undefined1 *)(*(longlong *)(DAT_18018bc60 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x260) =
       *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x260) + fVar9;
  *(undefined1 *)(*(longlong *)(lVar5 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x230) =
       *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x230) + fVar9;
  *(undefined1 *)(*(longlong *)(lVar5 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x210) =
       fVar9 + *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x210);
  *(undefined1 *)(*(longlong *)(lVar5 + 0x4008) + 0xc0) = 1;
  *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x30) =
       fVar8 + *(float *)(*(longlong *)(lVar5 + 0x4008) + 0x30);
  local_e8[0] = 0.0;
  local_e8[1] = 0.0;
  FUN_1800d0fb0(local_e8);
  FUN_1800c5d70();
  if (DAT_180166c40 == (local_b0 ^ (ulonglong)auStackY_128)) {
    return;
  }
  FUN_18011a9e0(local_b0 ^ (ulonglong)auStackY_128);
  pcVar3 = (code *)swi(3);
  (*pcVar3)();
  return;
}


