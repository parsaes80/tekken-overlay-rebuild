===== 0x180077bb0

void FUN_180077bb0(longlong *param_1)

{
  code *pcVar1;
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 ***_Size;
  undefined8 ***pppuVar5;
  ulonglong uVar6;
  longlong *plVar7;
  undefined8 ****ppppuVar8;
  longlong *****ppppplVar9;
  basic_ostream<char,std::char_traits<char>_> *pbVar10;
  void *pvVar11;
  void *pvVar12;
  ulonglong uVar13;
  longlong *plVar14;
  undefined8 *****pppppuVar15;
  longlong *plVar16;
  longlong *plVar17;
  undefined8 ****ppppuVar18;
  undefined8 ****ppppuVar19;
  longlong ****pppplVar20;
  undefined8 *****pppppuVar21;
  longlong local_210 [2];
  basic_ostream<char,std::char_traits<char>_> local_200 [32];
  longlong *local_1e0;
  longlong *local_1d8;
  longlong *local_1c0;
  ulonglong *local_1b8;
  int *local_1a8;
  ulonglong local_190;
  uint local_188;
  ios_base local_178 [96];
  longlong *local_118;
  longlong *local_110;
  undefined8 ****local_108;
  longlong ***ppplStack_100;
  undefined8 ***local_f8;
  undefined8 ***pppuStack_f0;
  longlong *local_e8;
  longlong *plStack_e0;
  longlong local_d8;
  undefined8 ****local_c8;
  longlong ***ppplStack_c0;
  undefined8 ***local_b8;
  undefined8 ***pppuStack_b0;
  undefined8 ****local_a8;
  longlong ***ppplStack_a0;
  undefined8 ***local_98;
  undefined8 ***pppuStack_90;
  longlong ****local_88;
  longlong lStack_80;
  undefined8 ***local_78;
  ulonglong uStack_70;
  undefined8 local_60;
  
  local_60 = 0xfffffffffffffffe;
  FUN_180006110(local_210,1);
  local_e8 = (longlong *)0x0;
  plStack_e0 = (longlong *)0x0;
  local_d8 = 0;
  local_118 = param_1;
  FUN_180008c60(&local_e8,param_1[2] - param_1[1] >> 5,param_1 + 1,param_1 + 2);
  plVar16 = plStack_e0;
  plVar17 = local_e8;
  local_88 = (longlong ****)&DAT_18016fce8;
  local_78 = (undefined8 ****)0xffffffff;
  lStack_80 = 0x20;
  if ((local_e8 != plStack_e0) && (plVar14 = local_e8 + 4, plVar14 != plStack_e0)) {
    uVar13 = 1;
    do {
      uVar6 = FUN_1800787b0(&local_88,uVar13 + 1);
      if ((uVar6 != uVar13) && (plVar7 = plVar17 + uVar6 * 4, plVar14 != plVar7)) {
        local_a8 = (undefined8 ****)*plVar14;
        ppplStack_a0 = (longlong ***)plVar14[1];
        local_98 = (undefined8 ***)plVar14[2];
        pppuStack_90 = (undefined8 ***)plVar14[3];
        lVar2 = *plVar7;
        lVar3 = plVar7[1];
        lVar4 = plVar7[3];
        plVar14[2] = plVar7[2];
        plVar14[3] = lVar4;
        *plVar14 = lVar2;
        plVar14[1] = lVar3;
        plVar7[2] = (longlong)local_98;
        plVar7[3] = (longlong)pppuStack_90;
        *plVar7 = (longlong)local_a8;
        plVar7[1] = (longlong)ppplStack_a0;
      }
      plVar14 = plVar14 + 4;
      uVar13 = uVar13 + 1;
    } while (plVar14 != plVar16);
  }
  local_c8 = (undefined8 *****)0x0;
  ppplStack_c0 = (longlong ***)0x0;
  local_b8 = (undefined8 ****)0x0;
  pppuStack_b0 = (undefined8 ****)0xf;
  plVar17 = plStack_e0;
  local_110 = plStack_e0;
  for (plVar16 = local_e8; plVar16 != plVar17; plVar16 = plVar16 + 4) {
    local_78 = (undefined8 ***)0x0;
    uStack_70 = 0;
    local_88 = (longlong ****)0x0;
    lStack_80 = 0;
    plVar14 = plVar16;
    if (0xf < (ulonglong)plVar16[3]) {
      plVar14 = (longlong *)*plVar16;
    }
    ppppuVar18 = (undefined8 ****)plVar16[2];
    if ((longlong)ppppuVar18 < 0) {
                    /* WARNING: Subroutine does not return */
      FUN_180004e20();
    }
    if (ppppuVar18 < (undefined8 ****)0x10) {
      local_78 = ppppuVar18;
      uStack_70 = 0xf;
      local_88 = (longlong ****)*plVar14;
      lStack_80 = plVar14[1];
    }
    else {
      uVar6 = (ulonglong)ppppuVar18 | 0xf;
      uVar13 = 0x16;
      if (0x16 < uVar6) {
        uVar13 = uVar6;
      }
      if (uVar6 < 0xfff) {
        local_88 = (longlong ****)FUN_18011a7d8(uVar13 + 1);
      }
      else {
        pppplVar20 = (longlong ****)FUN_18011a7d8(uVar13 + 0x28);
        local_88 = (longlong ****)((longlong)pppplVar20 + 0x27U & 0xffffffffffffffe0);
        local_88[-1] = (longlong ***)pppplVar20;
      }
      local_78 = ppppuVar18;
      uStack_70 = uVar13;
      memcpy(local_88,plVar14,(longlong)ppppuVar18 + 1);
    }
    ppppuVar18 = (undefined8 ****)local_78;
    pppuVar5 = pppuStack_b0;
    _Size = local_b8;
    pppppuVar15 = (undefined8 *****)local_c8;
    local_f8 = local_b8;
    pppuStack_f0 = pppuStack_b0;
    local_108 = local_c8;
    ppplStack_100 = ppplStack_c0;
    local_b8 = (undefined8 ****)0x0;
    pppuStack_b0 = (undefined8 ****)0xf;
    local_c8 = (undefined8 ****)((ulonglong)local_c8 & 0xffffffffffffff00);
    if ((undefined8 ****)_Size == (undefined8 ****)0x0) {
      ppppplVar9 = &local_88;
      if (0xf < uStack_70) {
        ppppplVar9 = (longlong *****)local_88;
      }
      if ((longlong)local_78 < 0) {
                    /* WARNING: Subroutine does not return */
        FUN_180004e20();
      }
      if (local_78 < (undefined8 ****)0x10) {
        pppppuVar15 = (undefined8 *****)*ppppplVar9;
        ppppplVar9 = (longlong *****)local_88;
        if (uStack_70 < 0x10) {
          ppppplVar9 = &local_88;
        }
        pppplVar20 = ppppplVar9[1];
        ppppuVar19 = (undefined8 ****)0xf;
      }
      else {
        ppppuVar8 = (undefined8 ****)((ulonglong)local_78 | 0xf);
        ppppuVar19 = (undefined8 ****)0x16;
        if ((undefined8 ****)0x16 < ppppuVar8) {
          ppppuVar19 = ppppuVar8;
        }
        if (ppppuVar8 < (undefined8 ****)0xfff) {
          pppppuVar15 = (undefined8 *****)FUN_18011a7d8((longlong)ppppuVar19 + 1);
        }
        else {
          ppppuVar8 = (undefined8 ****)FUN_18011a7d8((size_t)(ppppuVar19 + 5));
          pppppuVar15 = (undefined8 *****)((longlong)ppppuVar8 + 0x27U & 0xffffffffffffffe0);
          pppppuVar15[-1] = ppppuVar8;
        }
        memcpy(pppppuVar15,ppppplVar9,(longlong)ppppuVar18 + 1);
        pppplVar20 = (longlong ****)0x0;
        plVar17 = local_110;
      }
    }
    else {
      if (0x7ffffffffffffffd < (longlong)_Size) {
                    /* WARNING: Subroutine does not return */
        FUN_180004e20();
      }
      local_a8 = (undefined8 *****)0x0;
      ppplStack_a0 = (longlong ***)0x0;
      ppppuVar18 = (undefined8 ****)((longlong)_Size + 2);
      ppppuVar19 = (undefined8 ****)0xf;
      pppppuVar21 = &local_a8;
      if ((undefined8 ****)0xf < ppppuVar18) {
        ppppuVar19 = (undefined8 ****)0x7fffffffffffffff;
        if (-3 < (longlong)_Size) {
          ppppuVar8 = (undefined8 ****)((ulonglong)ppppuVar18 | 0xf);
          ppppuVar19 = (undefined8 ****)0x16;
          if ((undefined8 ****)0x16 < ppppuVar8) {
            ppppuVar19 = ppppuVar8;
          }
          if (ppppuVar8 < (undefined8 ****)0xfff) {
            pppppuVar21 = (undefined8 *****)FUN_18011a7d8((longlong)ppppuVar19 + 1);
            local_a8 = pppppuVar21;
            goto LAB_180077fd9;
          }
        }
        ppppuVar8 = (undefined8 ****)FUN_18011a7d8((size_t)(ppppuVar19 + 5));
        pppppuVar21 = (undefined8 *****)((longlong)ppppuVar8 + 0x27U & 0xffffffffffffffe0);
        pppppuVar21[-1] = ppppuVar8;
        local_a8 = pppppuVar21;
      }
LAB_180077fd9:
      if (pppuVar5 < (undefined8 ****)0x10) {
        pppppuVar15 = &local_108;
      }
      local_98 = ppppuVar18;
      pppuStack_90 = ppppuVar19;
      memcpy(pppppuVar21,pppppuVar15,(size_t)_Size);
      plVar17 = local_110;
      *(undefined2 *)((longlong)pppppuVar21 + (longlong)_Size) = 0x202c;
      *(undefined1 *)((longlong)pppppuVar21 + (longlong)_Size + 2) = 0;
      ppppplVar9 = &local_88;
      if (0xf < uStack_70) {
        ppppplVar9 = (longlong *****)local_88;
      }
      if ((undefined8 ****)((longlong)pppuStack_90 - (longlong)local_98) < local_78) {
        pppppuVar21 = (undefined8 *****)
                      FUN_180008af0(&local_a8,(ulonglong)local_78,local_78,ppppplVar9,
                                    (size_t)local_78);
      }
      else {
        ppppuVar18 = (undefined8 ****)((longlong)local_98 + (longlong)local_78);
        pppppuVar15 = &local_a8;
        if ((undefined8 ****)0xf < pppuStack_90) {
          pppppuVar15 = (undefined8 *****)local_a8;
        }
        pvVar11 = (void *)((longlong)local_98 + (longlong)pppppuVar15);
        local_98 = ppppuVar18;
        memmove(pvVar11,ppppplVar9,(size_t)local_78);
        *(undefined1 *)((longlong)pppppuVar15 + (longlong)ppppuVar18) = 0;
        pppppuVar21 = &local_a8;
      }
      pppppuVar15 = (undefined8 *****)*pppppuVar21;
      pppplVar20 = pppppuVar21[1];
      ppppuVar18 = pppppuVar21[2];
      ppppuVar19 = pppppuVar21[3];
      pppppuVar21[2] = (undefined8 ****)0x0;
      pppppuVar21[3] = (undefined8 ****)0xf;
      *(undefined1 *)pppppuVar21 = 0;
      if ((undefined8 ****)0xf < pppuStack_90) {
        pppppuVar21 = (undefined8 *****)local_a8;
        if ((0xfff < (longlong)pppuStack_90 + 1U) &&
           (pppppuVar21 = (undefined8 *****)local_a8[-1],
           0x1f < (ulonglong)((longlong)local_a8 + (-8 - (longlong)pppppuVar21))))
        goto LAB_1800781ed;
        free(pppppuVar21);
      }
    }
    if ((undefined8 ****)0xf < pppuStack_f0) {
      pppppuVar21 = (undefined8 *****)local_108;
      if ((0xfff < (longlong)pppuStack_f0 + 1U) &&
         (pppppuVar21 = (undefined8 *****)local_108[-1],
         0x1f < (ulonglong)((longlong)local_108 + (-8 - (longlong)pppppuVar21))))
      goto LAB_1800781ed;
      free(pppppuVar21);
    }
    local_f8 = (undefined8 ****)0x0;
    pppuStack_f0 = (undefined8 ****)0xf;
    local_108 = (undefined8 ****)((ulonglong)local_108 & 0xffffffffffffff00);
    if (0xf < uStack_70) {
      ppppplVar9 = (longlong *****)local_88;
      if ((0xfff < uStack_70 + 1) &&
         (ppppplVar9 = (longlong *****)local_88[-1],
         (undefined *)0x1f < (undefined *)((longlong)local_88 + (-8 - (longlong)ppppplVar9))))
      goto LAB_1800781ed;
      free(ppppplVar9);
    }
    if ((undefined8 ****)0xf < pppuStack_b0) {
      pppppuVar21 = (undefined8 *****)local_c8;
      if ((0xfff < (longlong)pppuStack_b0 + 1U) &&
         (pppppuVar21 = (undefined8 *****)local_c8[-1],
         0x1f < (ulonglong)((longlong)local_c8 + (-8 - (longlong)pppppuVar21)))) goto LAB_1800781ed;
      free(pppppuVar21);
    }
    local_c8 = pppppuVar15;
    ppplStack_c0 = (longlong ***)pppplVar20;
    local_b8 = ppppuVar18;
    pppuStack_b0 = ppppuVar19;
  }
  local_98 = local_b8;
  pppuStack_90 = pppuStack_b0;
  local_a8 = local_c8;
  ppplStack_a0 = ppplStack_c0;
  pbVar10 = FUN_1800066e0(local_200,"Tekken Overlay");
  plVar17 = local_118;
  pbVar10 = FUN_1800066e0(pbVar10," ");
  pbVar10 = FUN_1800066e0(pbVar10,"7.5.11-8.3.00.00-2");
  pbVar10 = FUN_1800066e0(pbVar10," ");
  pbVar10 = FUN_1800066e0(pbVar10,"[");
  pppppuVar15 = (undefined8 *****)local_a8;
  if (pppuStack_90 < (undefined8 ****)0x10) {
    pppppuVar15 = &local_a8;
  }
  ppppuVar18 = (undefined8 ****)local_98;
  pbVar10 = FUN_18000b680(pbVar10,pppppuVar15,(ulonglong)local_98);
  FUN_1800066e0(pbVar10,"]");
  local_88 = (longlong ****)0x0;
  lStack_80 = 0;
  local_78 = (undefined8 ****)0x0;
  uStack_70 = 0xf;
  if (((local_188 & 0x22) == 2) || (uVar13 = *local_1b8, uVar13 == 0)) {
    if (((local_188 & 4) == 0) && (*local_1c0 != 0)) {
      uVar13 = *local_1c0 + (longlong)*local_1a8;
      pvVar11 = (void *)*local_1e0;
      if (pvVar11 != (void *)0x0) goto LAB_18007831b;
    }
LAB_180078334:
    if ((longlong *****)(plVar17 + 4) != &local_88) goto LAB_180078348;
LAB_1800783d2:
    if (0xf < uStack_70) {
      ppppplVar9 = (longlong *****)local_88;
      if ((0xfff < uStack_70 + 1) &&
         (ppppplVar9 = (longlong *****)local_88[-1],
         (undefined *)0x1f < (undefined *)((longlong)local_88 + (-8 - (longlong)ppppplVar9))))
      goto LAB_1800781ed;
      free(ppppplVar9);
    }
  }
  else {
    if (uVar13 < local_190) {
      uVar13 = local_190;
    }
    pvVar11 = (void *)*local_1d8;
    if (pvVar11 == (void *)0x0) goto LAB_180078334;
LAB_18007831b:
    ppppuVar19 = (undefined8 ****)(uVar13 - (longlong)pvVar11);
    if ((undefined8 ****)0xf < ppppuVar19) {
      FUN_180009d50((longlong *)&local_88,(ulonglong)ppppuVar19,ppppuVar18,pvVar11);
      goto LAB_180078334;
    }
    local_78 = ppppuVar19;
    memmove(&local_88,pvVar11,(size_t)ppppuVar19);
    *(undefined1 *)((longlong)&local_88 + (longlong)ppppuVar19) = 0;
    if ((longlong *****)(plVar17 + 4) == &local_88) goto LAB_1800783d2;
LAB_180078348:
    if (0xf < (ulonglong)plVar17[7]) {
      pvVar11 = (void *)plVar17[4];
      pvVar12 = pvVar11;
      if ((0xfff < plVar17[7] + 1U) &&
         (pvVar12 = *(void **)((longlong)pvVar11 + -8),
         0x1f < (ulonglong)((longlong)pvVar11 + (-8 - (longlong)pvVar12)))) goto LAB_1800781ed;
      free(pvVar12);
    }
    plVar17[6] = (longlong)local_78;
    plVar17[7] = uStack_70;
    plVar17[4] = (longlong)local_88;
    plVar17[5] = lStack_80;
  }
  plVar16 = plVar17 + 4;
  if (0xf < (ulonglong)plVar17[7]) {
    plVar16 = (longlong *)plVar17[4];
  }
  *plVar17 = (longlong)plVar16;
  if ((undefined8 ****)0xf < pppuStack_90) {
    pppppuVar15 = (undefined8 *****)local_a8;
    if ((0xfff < (longlong)pppuStack_90 + 1U) &&
       (pppppuVar15 = (undefined8 *****)local_a8[-1],
       0x1f < (ulonglong)((longlong)local_a8 + (-8 - (longlong)pppppuVar15)))) goto LAB_1800781ed;
    free(pppppuVar15);
  }
  plVar17 = plStack_e0;
  if (local_e8 != (longlong *)0x0) {
    plVar16 = local_e8;
    if (local_e8 == plStack_e0) {
      uVar13 = local_d8 - (longlong)local_e8;
    }
    else {
      do {
        if (0xf < (ulonglong)plVar16[3]) {
          pvVar11 = (void *)*plVar16;
          pvVar12 = pvVar11;
          if ((0xfff < plVar16[3] + 1U) &&
             (pvVar12 = *(void **)((longlong)pvVar11 + -8),
             0x1f < (ulonglong)((longlong)pvVar11 + (-8 - (longlong)pvVar12)))) goto LAB_1800781ed;
          free(pvVar12);
        }
        plVar16[2] = 0;
        plVar16[3] = 0xf;
        *(undefined1 *)plVar16 = 0;
        plVar16 = plVar16 + 4;
      } while (plVar16 != plVar17);
      uVar13 = local_d8 - (longlong)local_e8;
    }
    plVar17 = local_e8;
    if ((0xfff < uVar13) &&
       (plVar17 = (longlong *)local_e8[-1],
       0x1f < (ulonglong)((longlong)local_e8 + (-8 - (longlong)plVar17)))) {
LAB_1800781ed:
                    /* WARNING: Does not return */
      pcVar1 = (code *)invalidInstructionException();
      (*pcVar1)();
    }
    free(plVar17);
  }
  FUN_1800095c0((longlong)local_178);
  std::ios_base::~ios_base(local_178);
  return;
}


===== 0x180077940

longlong * FUN_180077940(longlong *param_1)

{
  code *pcVar1;
  void *pvVar2;
  void *pvVar3;
  undefined8 *local_a0;
  undefined7 *local_98;
  longlong *local_90;
  longlong *local_88;
  undefined7 local_80;
  undefined4 uStack_79;
  undefined5 uStack_75;
  undefined8 local_70;
  ulonglong local_68;
  void *local_60;
  undefined8 local_58;
  undefined8 local_50;
  ulonglong local_48;
  void *local_40;
  undefined8 local_38;
  undefined8 local_30;
  ulonglong local_28;
  undefined8 local_20;
  
  local_20 = 0xfffffffffffffffe;
  *param_1 = 0;
  uStack_75 = 0;
  local_70 = 0xb;
  local_68 = 0xf;
  local_80 = 0x72756f6b726150;
  uStack_79 = 0x70697247;
  local_50 = 10;
  local_48 = 0xf;
  local_60 = (void *)0x6f536e6f74746f43;
  local_58 = 0x6b63;
  local_38 = 0;
  local_30 = 8;
  local_28 = 0xf;
  local_40 = (void *)0x6e694747616c754b;
  local_a0 = &local_20;
  param_1[1] = 0;
  param_1[2] = 0;
  param_1[3] = 0;
  local_98 = &local_80;
  FUN_180008c60(param_1 + 1,3,&local_98,&local_a0);
  if (0xf < local_28) {
    pvVar3 = local_40;
    if ((0xfff < local_28 + 1) &&
       (pvVar3 = *(void **)((longlong)local_40 + -8),
       0x1f < (ulonglong)((longlong)local_40 + (-8 - (longlong)pvVar3)))) goto LAB_180077b37;
    free(pvVar3);
  }
  local_30 = 0;
  local_28 = 0xf;
  local_40 = (void *)((ulonglong)local_40 & 0xffffffffffffff00);
  if (0xf < local_48) {
    pvVar3 = local_60;
    if ((0xfff < local_48 + 1) &&
       (pvVar3 = *(void **)((longlong)local_60 + -8),
       0x1f < (ulonglong)((longlong)local_60 + (-8 - (longlong)pvVar3)))) goto LAB_180077b37;
    free(pvVar3);
  }
  local_50 = 0;
  local_48 = 0xf;
  local_60 = (void *)((ulonglong)local_60 & 0xffffffffffffff00);
  if (0xf < local_68) {
    pvVar2 = (void *)CONCAT17((undefined1)uStack_79,local_80);
    pvVar3 = pvVar2;
    if ((0xfff < local_68 + 1) &&
       (pvVar3 = *(void **)((longlong)pvVar2 + -8),
       0x1f < (ulonglong)((longlong)pvVar2 + (-8 - (longlong)pvVar3)))) {
LAB_180077b37:
                    /* WARNING: Does not return */
      pcVar1 = (code *)invalidInstructionException();
      (*pcVar1)();
    }
    free(pvVar3);
  }
  local_88 = param_1 + 4;
  param_1[4] = 0;
  param_1[5] = 0;
  param_1[6] = 0;
  param_1[7] = 0xf;
  local_90 = param_1 + 1;
  FUN_180077bb0(param_1);
  return param_1;
}


