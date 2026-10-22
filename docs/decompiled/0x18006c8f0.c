===== 0x18006c8f0

void FUN_18006c8f0(longlong *param_1,undefined8 param_2,undefined8 param_3,float ****param_4)

{
  char cVar1;
  byte bVar2;
  char cVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  float *pfVar6;
  longlong lVar7;
  byte *pbVar8;
  byte *pbVar9;
  byte *pbVar10;
  undefined8 uVar11;
  byte *pbVar12;
  undefined *puVar13;
  float *pfVar14;
  float ****ppppfVar15;
  uint uVar16;
  float fVar17;
  float fVar18;
  float local_90 [2];
  undefined8 local_88;
  longlong lStack_80;
  undefined8 local_78;
  undefined8 local_70;
  
  local_70 = 0xfffffffffffffffe;
  FUN_180058480((byte *)"Display Settings",(byte *)0x0,(float *)&DAT_180122f98,param_4);
  uVar11 = 0;
  puVar13 = &DAT_180122f98;
  FUN_180058480((byte *)"FPS Unlocker",(byte *)0x0,(float *)&DAT_180122f98,param_4);
  FUN_18007a890((longlong *)param_1[2]);
  FUN_18006ee10((byte *)param_1[0xc],uVar11,puVar13,param_4);
  FUN_180058810();
  pbVar12 = DAT_180171818;
  if (DAT_180171830 < 0x10) {
    pbVar12 = (byte *)&DAT_180171818;
  }
  puVar13 = &DAT_180122f98;
  FUN_180058480((byte *)"FOV Changer",pbVar12,(float *)&DAT_180122f98,param_4);
  FUN_180021d60((undefined8 *)param_1[0x14],pbVar12,(longlong)puVar13,(ulonglong)param_4);
  FUN_180058810();
  local_88 = (undefined8 *)0x8080000080800000;
  pbVar12 = DAT_1801717f8;
  if (DAT_180171810 < 0x10) {
    pbVar12 = (byte *)&DAT_1801717f8;
  }
  pfVar14 = (float *)&local_88;
  FUN_180058480((byte *)0x180135706,pbVar12,(float *)&local_88,param_4);
  FUN_18006d8c0((char *)param_1[0x10],pbVar12,pfVar14,param_4);
  FUN_180058810();
  pbVar12 = (byte *)((longlong)param_1 + 0x349);
  uVar4 = FUN_1800d0760((byte *)"Credits OLED Fix",pbVar12);
  if ((char)uVar4 != '\0') {
    cVar3 = *(char *)((longlong)param_1 + 0x349);
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0x150);
    *(char *)(lVar7 + 0x150) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x168),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x160),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0x158),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  uVar4 = DAT_180171850;
  pbVar9 = DAT_180171838;
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar5 = FUN_1800b1720(0);
  if ((char)uVar5 != '\0') {
    pbVar8 = (byte *)&DAT_180171838;
    if (0xf < uVar4) {
      pbVar8 = pbVar9;
    }
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar8,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar8,pbVar12,pfVar14,param_4);
  }
  FUN_1800cee10("Global Illumination Quality",(longlong)pbVar12,pfVar14,param_4);
  FUN_180079770(param_1 + 0x17,(longlong)pbVar12,pfVar14,param_4);
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171678;
  if (DAT_180171690 < 0x10) {
    pbVar9 = (byte *)&DAT_180171678;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,pbVar12,pfVar14,param_4);
  }
  FUN_1800cee10("Reflection Quality",(longlong)pbVar12,pfVar14,param_4);
  FUN_180079770(param_1 + 0x26,(longlong)pbVar12,pfVar14,param_4);
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171698;
  if (DAT_1801716b0 < 0x10) {
    pbVar9 = (byte *)&DAT_180171698;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,pbVar12,pfVar14,param_4);
  }
  FUN_1800cee10("Global Illumination Method",(longlong)pbVar12,pfVar14,param_4);
  fVar17 = FUN_1800c6150();
  if (fVar17 <= *(float *)(param_1 + 0x16)) {
    fVar17 = *(float *)(param_1 + 0x16);
  }
  *(float *)(param_1 + 0x16) = fVar17;
  FUN_180079770(param_1 + 0x35,(longlong)pbVar12,pfVar14,param_4);
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_1801716b8;
  if (DAT_1801716d0 < 0x10) {
    pbVar9 = (byte *)&DAT_1801716b8;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,pbVar12,pfVar14,param_4);
  }
  fVar17 = FUN_1800c6150();
  if (fVar17 <= *(float *)(param_1 + 0x16)) {
    fVar17 = *(float *)(param_1 + 0x16);
  }
  *(float *)(param_1 + 0x16) = fVar17;
  FUN_1800cee10("Reflection Method",(longlong)pbVar12,pfVar14,param_4);
  FUN_180079770(param_1 + 0x44,(longlong)pbVar12,pfVar14,param_4);
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_1801716d8;
  if (DAT_1801716f0 < 0x10) {
    pbVar9 = (byte *)&DAT_1801716d8;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,pbVar12,pfVar14,param_4);
  }
  FUN_1800cee10("Anti Aliasing Method",(longlong)pbVar12,pfVar14,param_4);
  FUN_180079770(param_1 + 0x53,(longlong)pbVar12,pfVar14,param_4);
  pbVar12 = (byte *)((longlong)param_1 + 0x332);
  uVar4 = FUN_1800d0760((byte *)"Disable Upscaling",pbVar12);
  if ((char)uVar4 != '\0') {
    cVar3 = *(char *)((longlong)param_1 + 0x332);
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0xd0);
    *(char *)(lVar7 + 0xd0) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0xe8),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0xe0),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0xd8),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171798;
  if (DAT_1801717b0 < 0x10) {
    pbVar9 = (byte *)&DAT_180171798;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,uVar11,pfVar14,param_4);
  }
  pbVar12 = (byte *)((longlong)param_1 + 0x331);
  uVar4 = FUN_1800d0760((byte *)"Disable Baked-in Lighting",pbVar12);
  if ((char)uVar4 != '\0') {
    cVar3 = *(char *)((longlong)param_1 + 0x331);
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0xb0);
    *(char *)(lVar7 + 0xb0) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 200),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0xc0),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0xb8),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171718;
  if (DAT_180171730 < 0x10) {
    pbVar9 = (byte *)&DAT_180171718;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,uVar11,pfVar14,param_4);
  }
  pbVar12 = (byte *)((longlong)param_1 + 0x333);
  uVar4 = FUN_1800d0760((byte *)"Disable Character Lights",pbVar12);
  if ((char)uVar4 != '\0') {
    cVar3 = *(char *)((longlong)param_1 + 0x333);
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0xf0);
    *(char *)(lVar7 + 0xf0) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x108),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x100),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0xf8),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171738;
  if (DAT_180171750 < 0x10) {
    pbVar9 = (byte *)&DAT_180171738;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,uVar11,pfVar14,param_4);
  }
  pbVar12 = (byte *)(param_1 + 0x69);
  uVar4 = FUN_1800d0760((byte *)"Disable Other Lights",pbVar12);
  if ((char)uVar4 != '\0') {
    cVar3 = (char)param_1[0x69];
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0x130);
    *(char *)(lVar7 + 0x130) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x148),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x140),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0x138),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  pbVar9 = DAT_180171758;
  if (DAT_180171770 < 0x10) {
    pbVar9 = (byte *)&DAT_180171758;
  }
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar4 = FUN_1800b1720(0);
  if ((char)uVar4 != '\0') {
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    uVar11 = 0;
    FUN_1800cee00(pbVar9,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar9,uVar11,pfVar14,param_4);
  }
  pbVar9 = (byte *)((longlong)param_1 + 0x334);
  pbVar12 = pbVar9;
  uVar4 = FUN_1800d0760((byte *)"Custom Character Lighting Color",pbVar9);
  if ((char)uVar4 != '\0') {
    cVar3 = *(char *)((longlong)param_1 + 0x334);
    lVar7 = *param_1;
    cVar1 = *(char *)(lVar7 + 0x110);
    *(char *)(lVar7 + 0x110) = cVar3;
    if (cVar1 != cVar3) {
      if (cVar3 == '\0') {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x128),&local_88);
      }
      else {
        FUN_18007d3f0(*(longlong *)(lVar7 + 0x120),&local_88);
      }
    }
    local_78 = (float *)CONCAT71(local_78._1_7_,cVar3);
    local_88 = &local_78;
    pbVar12 = (byte *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0x118),pbVar12);
  }
  FUN_1800c6050(0.0,-1.0);
  uVar4 = DAT_180171790;
  pbVar8 = DAT_180171778;
  FUN_1800cee10("(?)",(longlong)pbVar12,pfVar14,param_4);
  uVar5 = FUN_1800b1720(0);
  if ((char)uVar5 != '\0') {
    pbVar10 = (byte *)&DAT_180171778;
    if (0xf < uVar4) {
      pbVar10 = pbVar8;
    }
    FUN_1800c6490();
    fVar17 = (float)FUN_1800c4070();
    FUN_1800c3ef0(fVar17 * 35.0);
    pbVar12 = (byte *)0x0;
    FUN_1800cee00(pbVar10,(byte *)0x0);
    FUN_1800c3f40();
    thunk_FUN_1800bfaa0(pbVar10,pbVar12,pfVar14,param_4);
  }
  bVar2 = *pbVar9;
  local_90[0]._0_1_ = bVar2;
  if (bVar2 == 0) {
    pbVar12 = (byte *)CONCAT71((int7)((ulonglong)pbVar12 >> 8),1);
    FUN_1800c3d80(4,'\x01');
    pfVar6 = (float *)FUN_1800a8940();
    FUN_1800a8e40(0,*pfVar6 * 0.5);
  }
  FUN_1800cee10("Character Lighting Color:",(longlong)pbVar12,pfVar14,param_4);
  lVar7 = *(longlong *)(DAT_18018bc60 + 0x48);
  if (lVar7 == 0) {
    lVar7 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
  }
  FUN_1800a8490(*(float *)(lVar7 + 0x14) * 16.0);
  cVar3 = FUN_1800e02d0((byte *)"##CharacterLightingColor",(double *)(param_1 + 0x67),0);
  if (cVar3 != '\0') {
    lVar7 = *param_1;
    local_88 = (undefined8 *)param_1[0x67];
    lStack_80 = param_1[0x68];
    *(undefined8 **)(lVar7 + 0x50) = local_88;
    *(longlong *)(lVar7 + 0x58) = lStack_80;
    local_78 = (float *)&local_88;
    FUN_18007d3f0(*(longlong *)(lVar7 + 0x60),&local_78);
  }
  if (bVar2 == 0) {
    FUN_1800c3e00();
    FUN_1800a9150(1);
  }
  FUN_180058810();
  puVar13 = &DAT_180122f98;
  uVar11 = 0;
  FUN_180058480((byte *)"Performance Tweaks",(byte *)0x0,(float *)&DAT_180122f98,param_4);
  FUN_18007bc20((longlong *)param_1[8],uVar11,puVar13,param_4);
  FUN_180058810();
  uVar11 = CONCAT71((int7)((ulonglong)param_4 >> 8),1);
  FUN_1800a9b60((float *)&local_88,&DAT_1801357e2,(byte *)0x0,'\x01',-1.0);
  fVar17 = local_88._4_4_;
  lVar7 = FUN_1800a8940();
  FUN_1800c1170((float *)&local_78,0,0x3f800000,
                (uint)(*(float *)(lVar7 + 0x40) + *(float *)(lVar7 + 0x40) + fVar17));
  fVar17 = FUN_1800c62b0();
  fVar18 = FUN_1800c62b0();
  lVar7 = FUN_1800a8940();
  local_78._4_4_ = ((fVar18 * -0.5 + fVar17) - *(float *)(lVar7 + 0x50)) + local_78._4_4_;
  FUN_1800c1120((undefined8 *)local_90);
  fVar18 = local_78._4_4_;
  fVar17 = local_90[1];
  local_90[0] = -1.1754944e-38;
  local_90[1] = -1.1754944e-38;
  pbVar12 = DAT_1801717b8;
  if (DAT_1801717d0 < 0x10) {
    pbVar12 = (byte *)&DAT_1801717b8;
  }
  pfVar14 = local_90;
  FUN_180058480((byte *)"Custom Config",pbVar12,pfVar14,uVar11);
  FUN_1800cee10("ConsoleCommands",(longlong)pbVar12,pfVar14,uVar11);
  uVar16 = -(uint)(fVar17 - fVar18 < 128.0);
  local_90[1] = (float)(~uVar16 & (uint)-fVar18 | uVar16 & 0x43000000);
  local_90[0] = -1.1754944e-38;
  pfVar14 = local_90;
  ppppfVar15 = (float ****)0x0;
  FUN_1800e5f20((byte *)"##ConsoleCommands",(float *)(param_1 + 0x62),(undefined8 *)pfVar14,0,0,0);
  local_90[0] = 0.0;
  local_90[1] = 0.0;
  cVar3 = FUN_1800cfa40((byte *)"Apply",(undefined8 *)local_90);
  if (cVar3 != '\0') {
    FUN_18005bb00((longlong *)(*param_1 + 0x68),param_1 + 0x62,pfVar14);
  }
  FUN_180058810();
  pbVar12 = DAT_1801717d8;
  if (DAT_1801717f0 < 0x10) {
    pbVar12 = (byte *)&DAT_1801717d8;
  }
  puVar13 = &DAT_180122f98;
  FUN_180058480((byte *)"Engine Show Flags",pbVar12,(float *)&DAT_180122f98,ppppfVar15);
  FUN_18001f3d0(param_1[0x12],(longlong)pbVar12,puVar13,ppppfVar15);
  FUN_180058810();
  return;
}


