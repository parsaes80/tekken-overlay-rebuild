===== 0x1800d0760

ulonglong FUN_1800d0760(byte *param_1,byte *param_2)

{
  longlong *plVar1;
  longlong lVar2;
  code *pcVar3;
  longlong lVar4;
  char cVar5;
  float fVar6;
  float fVar7;
  uint uVar8;
  uint uVar9;
  ulonglong uVar10;
  ulonglong uVar11;
  char *pcVar12;
  byte *pbVar13;
  float fVar14;
  float fVar15;
  float fVar16;
  float fVar17;
  undefined1 auStackY_128 [32];
  float local_ec;
  float local_e8;
  byte local_e2;
  byte local_e1;
  float local_e0;
  float local_dc;
  float local_d8;
  float local_d4;
  float local_d0;
  float local_cc;
  undefined8 local_c8;
  ulonglong local_c0;
  
  lVar4 = DAT_18018bc60;
  local_c0 = DAT_180166c40 ^ (ulonglong)auStackY_128;
  *(undefined1 *)(*(longlong *)(DAT_18018bc60 + 0x4008) + 0xc0) = 1;
  plVar1 = *(longlong **)(lVar4 + 0x4008);
  if (*(char *)((longlong)plVar1 + 0xc3) == '\0') {
    fVar6 = (float)FUN_1800af650(plVar1,param_1,(byte *)0x0);
    FUN_1800a9b60(&local_d0,param_1,(byte *)0x0,'\x01',-1.0);
    fVar15 = FUN_1800c62b0();
    lVar2 = plVar1[0x22];
    fVar14 = (float)lVar2;
    fVar7 = (float)((ulonglong)lVar2 >> 0x20);
    fVar17 = *(float *)(lVar4 + 0x3930);
    fVar16 = 0.0;
    if (0.0 < local_d0) {
      fVar16 = local_d0 + *(float *)(lVar4 + 0x3944);
    }
    local_d4 = fVar17 + fVar17 + local_cc + fVar7;
    local_d8 = fVar16 + fVar15 + fVar14;
    local_c8 = CONCAT44(local_d4 - fVar7,local_d8 - fVar14);
    local_e0 = fVar14;
    local_dc = fVar7;
    FUN_1800c1560((float *)&local_c8,fVar17);
    uVar11 = 0;
    cVar5 = FUN_1800c1760(&local_e0,(int)fVar6,(float *)0x0,0);
    if (cVar5 != '\0') {
      pbVar13 = &local_e2;
      uVar10 = FUN_1800cf010(&local_e0,fVar6,&local_e1,pbVar13,0);
      uVar11 = uVar10 & 0xffffffff;
      if ((char)uVar10 != '\0') {
        *param_2 = *param_2 ^ 1;
        FUN_1800b16e0((int)fVar6);
      }
      fVar16 = fVar15 + fVar14;
      FUN_1800aa2c0((undefined8 *)&local_e0,(int)fVar6,1);
      fVar17 = *(float *)(lVar4 + 0x3934);
      uVar8 = 7;
      if (local_e1 != 0) {
        uVar8 = local_e2 | 8;
      }
      uVar8 = FUN_1800a8950(uVar8,1.0);
      uVar10 = CONCAT71((int7)((ulonglong)pbVar13 >> 8),1);
      FUN_1800a9d20(lVar2,CONCAT44(fVar15 + fVar7,fVar16),uVar8,'\x01',fVar17);
      uVar9 = FUN_1800a8950(0x12,1.0);
      uVar8 = *(uint *)(lVar4 + 0x497c);
      if ((uVar8 & 0x40) == 0) {
        if (*param_2 == 1) {
          fVar17 = 1.0;
          if (1.0 <= (float)(int)(fVar15 / 6.0)) {
            fVar17 = (float)(int)(fVar15 / 6.0);
          }
          FUN_1800a1c90((int *)plVar1[0x55],CONCAT44(fVar17 + fVar7,fVar17 + fVar14),uVar9,
                        fVar15 - (fVar17 + fVar17));
        }
      }
      else {
        local_ec = 1.0;
        if (1.0 <= (float)(int)(fVar15 / 3.6)) {
          local_ec = (float)(int)(fVar15 / 3.6);
        }
        local_c8 = CONCAT44((fVar15 + fVar7) - local_ec,fVar16 - local_ec);
        local_e8 = local_ec + fVar7;
        local_ec = local_ec + fVar14;
        uVar10 = (ulonglong)uVar9;
        FUN_18008a870((int *)plVar1[0x55],&local_ec,(float *)&local_c8,uVar9,
                      *(float *)(lVar4 + 0x3934),0);
      }
      local_c8 = CONCAT44(*(float *)(lVar4 + 0x3930) + fVar7,*(float *)(lVar4 + 0x3944) + fVar16);
      if (*(char *)(lVar4 + 0x5fa8) == '\x01') {
        if ((uVar8 & 0x40) == 0) {
          pcVar12 = "[ ]";
          if (*param_2 != 0) {
            pcVar12 = "[x]";
          }
        }
        else {
          pcVar12 = "[~]";
        }
        FUN_1800a93f0((longlong)&local_c8,pcVar12,(char *)0x0,uVar10);
      }
      if (0.0 < local_d0) {
        FUN_1800a9240(local_c8,param_1,(byte *)0x0,'\x01');
      }
    }
  }
  else {
    uVar11 = 0;
  }
  if (DAT_180166c40 != (local_c0 ^ (ulonglong)auStackY_128)) {
    FUN_18011a9e0(local_c0 ^ (ulonglong)auStackY_128);
    pcVar3 = (code *)swi(3);
    uVar11 = (*pcVar3)();
    return uVar11;
  }
  return uVar11;
}


