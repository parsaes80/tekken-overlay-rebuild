===== 0x18003ea70

void FUN_18003ea70(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  longlong *plVar1;
  code *pcVar2;
  uint uVar3;
  char cVar4;
  ulonglong uVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  byte ****ppppbVar9;
  undefined8 uVar10;
  char *pcVar11;
  undefined8 *puVar12;
  ulonglong uVar13;
  byte *****pppppbVar14;
  undefined8 uVar15;
  undefined8 uVar16;
  uint uVar17;
  float fVar18;
  float fVar19;
  undefined8 local_158;
  float local_150;
  float local_14c;
  float local_148 [2];
  undefined8 local_140;
  undefined8 local_138;
  ulonglong local_130;
  ulonglong local_128;
  undefined8 uStack_120;
  undefined8 local_118;
  ulonglong local_108;
  ulonglong local_100;
  longlong local_f8 [7];
  longlong *local_c0;
  float local_b8;
  float local_b4;
  undefined8 *local_b0;
  byte ****local_a8;
  undefined8 uStack_a0;
  ulonglong local_98;
  ulonglong uStack_90;
  undefined8 local_80;
  
  local_80 = 0xfffffffffffffffe;
  if (*(char *)(param_1 + 6) == '\x01') {
    pcVar11 = "Settings";
    puVar12 = (undefined8 *)0x0;
    uVar10 = 0;
    uVar5 = FUN_1800b9f80((byte *)0x18013435d,(undefined1 *)0x0,0);
    if ((char)uVar5 != '\0') {
      lVar6 = FUN_1800b1e20();
      lVar7 = *(longlong *)(DAT_18018bc60 + 0x48);
      if (lVar7 == 0) {
        lVar7 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
      }
      fVar18 = *(float *)(lVar7 + 0x14) * 64.0;
      fVar19 = *(float *)(lVar7 + 0x14) * 36.0;
      local_140 = CONCAT44(fVar19,fVar18);
      local_138 = CONCAT44(((float)((ulonglong)*(undefined8 *)(lVar6 + 8) >> 0x20) - fVar19) * 0.5,
                           ((float)*(undefined8 *)(lVar6 + 8) - fVar18) * 0.5);
      FUN_1800c3f90(&local_138,4);
      FUN_1800c3fb0((float *)&local_140,4);
      uVar17 = 0;
      FUN_1800a9b60(&local_b8,&DAT_1801357e2,(byte *)0x0,'\x01',-1.0);
      lVar7 = FUN_1800a8940();
      fVar18 = *(float *)(lVar7 + 0x40);
      lVar7 = FUN_1800a8940();
      FUN_1800c1170(&local_150,0,
                    (uint)(*(float *)(lVar7 + 0x3c) + *(float *)(lVar7 + 0x3c) + local_b8),
                    (uint)(fVar18 + fVar18 + local_b4));
      local_b0 = param_1;
      if ((*(int *)(*(longlong *)((longlong)ThreadLocalStoragePointer + (ulonglong)_tls_index * 8) +
                   0x2c) < DAT_180171618) && (FUN_18011a848(&DAT_180171618), DAT_180171618 == -1)) {
        lVar7 = *(longlong *)(DAT_18018bc60 + 0x48);
        if (lVar7 == 0) {
          lVar7 = **(longlong **)(*(longlong *)(DAT_18018bc60 + 0x38) + 0x60);
        }
        DAT_180171614 = *(float *)(lVar7 + 0x14) * 16.0;
        _Init_thread_footer(&DAT_180171618);
        param_1 = local_b0;
      }
      FUN_1800c62d0(&local_158);
      FUN_1800c6300((undefined8 *)local_148);
      lVar7 = FUN_1800a8940();
      fVar18 = (-*(float *)(lVar7 + 0x50) - *(float *)(lVar7 + 0x50)) - local_14c;
      local_118 = (undefined8 *)0x0;
      FUN_1800a90b0(0xe,&local_118);
      local_118 = (undefined8 *)CONCAT44(fVar18,DAT_180171614);
      uVar10 = 0;
      FUN_1800c0970((byte *)"navigation",(float *)&local_118,1,0);
      FUN_1800a9150(1);
      FUN_1800c1120(&local_118);
      local_130 = (ulonglong)local_118 & 0xffffffff;
      while( true ) {
        uVar5 = (ulonglong)uVar17;
        uVar16 = 0xaaaaaaaaaaaaaaab;
        uVar13 = ((longlong)(param_1[4] - param_1[3]) >> 5) * -0x5555555555555555;
        if (uVar13 < uVar5 || uVar13 - uVar5 == 0) break;
        FUN_180043680(&local_118,(undefined8 *)(param_1[3] + uVar5 * 0x60));
        uVar5 = local_108;
        uVar3 = DAT_180171610;
        if (local_108 == 0) {
          uStack_a0 = 0;
          local_98 = 4;
          local_a8 = (byte ****)0x6c6c756e;
joined_r0x00018003ed2e:
          uStack_90 = 0xf;
        }
        else {
          local_98 = 0;
          uStack_90 = 0;
          local_a8 = (byte ****)0x0;
          uStack_a0 = 0;
          puVar12 = &local_118;
          if (0xf < local_100) {
            puVar12 = local_118;
          }
          if ((longlong)local_108 < 0) {
                    /* WARNING: Subroutine does not return */
            FUN_180004e20();
          }
          if (local_108 < 0x10) {
            local_98 = local_108;
            uStack_90 = 0xf;
            local_a8 = (byte ****)*puVar12;
            uStack_a0 = puVar12[1];
            goto joined_r0x00018003ed2e;
          }
          uVar8 = local_108 | 0xf;
          uVar13 = 0x16;
          if (0x16 < uVar8) {
            uVar13 = uVar8;
          }
          if (uVar8 < 0xfff) {
            local_a8 = (byte ****)FUN_18011a7d8(uVar13 + 1);
          }
          else {
            ppppbVar9 = (byte ****)FUN_18011a7d8(uVar13 + 0x28);
            local_a8 = (byte ****)((longlong)ppppbVar9 + 0x27U & 0xffffffffffffffe0);
            local_a8[-1] = (byte ***)ppppbVar9;
          }
          local_98 = uVar5;
          uStack_90 = uVar13;
          memcpy(local_a8,puVar12,uVar5 + 1);
          param_1 = local_b0;
        }
        if (uVar17 == uVar3) {
          local_128 = 0x3ecccccd00000000;
          uStack_120 = 0x3f80000000000000;
          FUN_1800a8cb0(0x15,&local_128);
          local_128 = 0x3ecccccd00000000;
          uStack_120 = 0x3f80000000000000;
          FUN_1800a8cb0(0x16,&local_128);
          local_128 = 0x3ecccccd00000000;
          uStack_120 = 0x3f80000000000000;
          FUN_1800a8cb0(0x17,&local_128);
        }
        pppppbVar14 = &local_a8;
        if (0xf < uStack_90) {
          pppppbVar14 = (byte *****)local_a8;
        }
        cVar4 = FUN_1800cfa40((byte *)pppppbVar14,&local_130);
        if (cVar4 != '\0') {
          DAT_180171610 = uVar17;
        }
        if (uVar17 == uVar3) {
          FUN_1800a8d50(1);
          FUN_1800a8d50(1);
          FUN_1800a8d50(1);
        }
        if (0xf < uStack_90) {
          pppppbVar14 = (byte *****)local_a8;
          if ((0xfff < uStack_90 + 1) &&
             (pppppbVar14 = (byte *****)local_a8[-1],
             (byte *)0x1f < (byte *)((longlong)local_a8 + (-8 - (longlong)pppppbVar14))))
          goto LAB_18003eec2;
          free(pppppbVar14);
        }
        if (local_c0 != (longlong *)0x0) {
          (**(code **)(*local_c0 + 0x20))(local_c0,local_c0 != local_f8);
          local_c0 = (longlong *)0x0;
        }
        if (0xf < local_100) {
          puVar12 = local_118;
          if ((0xfff < local_100 + 1) &&
             (puVar12 = (undefined8 *)local_118[-1],
             0x1f < (ulonglong)((longlong)local_118 + (-8 - (longlong)puVar12)))) {
LAB_18003eec2:
                    /* WARNING: Does not return */
            pcVar2 = (code *)invalidInstructionException();
            (*pcVar2)();
          }
          free(puVar12);
        }
        uVar17 = uVar17 + 1;
      }
      local_118 = (undefined8 *)0x0;
      puVar12 = &local_118;
      uVar15 = 0xe;
      FUN_1800a90b0(0xe,puVar12);
      FUN_1800c13e0(uVar15,puVar12,uVar16,uVar10);
      FUN_1800c6050(0.0,-1.0);
      local_118 = (undefined8 *)CONCAT44(fVar18,0x41000000);
      FUN_1800cfa50((byte *)"splitter",&local_118,0);
      uVar10 = FUN_1800c08b0();
      if ((char)uVar10 != '\0') {
        lVar7 = FUN_1800b1e20();
        DAT_180171614 = *(float *)(lVar7 + 0xe0) + DAT_180171614;
        fVar19 = local_148[0] + -64.0 + -8.0;
        if (((fVar19 < DAT_180171614) || (fVar19 = DAT_180171614, DAT_180171614 < 64.0)) &&
           (DAT_180171614 = 64.0, 64.0 <= fVar19)) {
          DAT_180171614 = fVar19;
        }
      }
      FUN_1800c6050(0.0,-1.0);
      local_118 = (undefined8 *)((ulonglong)(uint)fVar18 << 0x20);
      uVar10 = 1;
      param_4 = 0;
      FUN_1800c0970((byte *)"details",(float *)&local_118,1,0);
      FUN_1800a9150(1);
      uVar5 = (ulonglong)(int)DAT_180171610;
      if (-1 < (longlong)uVar5) {
        uVar10 = 0xaaaaaaaaaaaaaaab;
        uVar13 = ((longlong)(param_1[4] - param_1[3]) >> 5) * -0x5555555555555555;
        if ((uVar5 <= uVar13 && uVar13 - uVar5 != 0) &&
           (plVar1 = *(longlong **)(param_1[3] + 0x58 + uVar5 * 0x60), plVar1 != (longlong *)0x0)) {
          (**(code **)(*plVar1 + 0x10))();
        }
      }
      local_118 = (undefined8 *)0x0;
      puVar12 = &local_118;
      uVar16 = 0xe;
      FUN_1800a90b0(0xe,puVar12);
      FUN_1800c13e0(uVar16,puVar12,uVar10,param_4);
      FUN_1800a9150(1);
      FUN_1800d0f30();
      local_118 = (undefined8 *)0xbf800000;
      pcVar11 = "Save";
      puVar12 = &local_118;
      cVar4 = FUN_1800cfa40(&DAT_1801357e2,puVar12);
      if (cVar4 != '\0') {
        pcVar11 = (char *)*param_1;
        puVar12 = &local_118;
        FUN_18007d3f0((longlong)pcVar11,puVar12);
      }
    }
    FUN_1800bfaa0(pcVar11,puVar12,uVar10,param_4);
  }
  return;
}


