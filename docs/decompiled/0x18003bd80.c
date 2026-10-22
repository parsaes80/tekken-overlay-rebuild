===== 0x18003bd80

/* WARNING: Removing unreachable block (ram,0x00018003cd8d) */
/* WARNING: Removing unreachable block (ram,0x00018003c772) */
/* WARNING: Removing unreachable block (ram,0x00018003c810) */
/* WARNING: Removing unreachable block (ram,0x00018003ceae) */
/* WARNING: Restarted to delay deadcode elimination for space: stack */

void FUN_18003bd80(undefined **param_1)

{
  longlong *plVar1;
  int *piVar2;
  undefined **ppuVar3;
  undefined **ppuVar4;
  undefined **ppuVar5;
  code *pcVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  undefined8 *puVar11;
  longlong lVar12;
  undefined8 uVar13;
  void *pvVar14;
  char *pcVar15;
  undefined *puVar16;
  char ******ppppppcVar17;
  longlong *plVar18;
  void *local_178 [3];
  ulonglong local_160;
  undefined *local_158;
  longlong *plStack_150;
  undefined *local_148;
  longlong *plStack_140;
  undefined *local_138;
  longlong *plStack_130;
  char *local_128;
  longlong *plStack_120;
  undefined *local_118;
  longlong *plStack_110;
  undefined *local_108;
  longlong *plStack_100;
  undefined *local_f8;
  longlong *plStack_f0;
  undefined *local_e8;
  longlong *plStack_e0;
  undefined4 *local_d8;
  longlong *plStack_d0;
  undefined8 local_c8;
  undefined8 uStack_c0;
  undefined8 local_b8;
  code *pcStack_b0;
  undefined **local_a8;
  undefined **local_a0;
  longlong *plStack_98;
  longlong *local_90;
  undefined ***local_70;
  undefined8 *local_68;
  undefined8 local_60;
  
  local_60 = 0xfffffffffffffffe;
  FUN_18003de30(&local_c8);
  uVar7 = (undefined4)local_c8;
  uVar8 = local_c8._4_4_;
  uVar9 = (undefined4)uStack_c0;
  uVar10 = uStack_c0._4_4_;
  local_c8 = (undefined **)0x0;
  uStack_c0 = (undefined **)0x0;
  plVar18 = (longlong *)param_1[0xf];
  *(undefined4 *)(param_1 + 0xe) = uVar7;
  *(undefined4 *)((longlong)param_1 + 0x74) = uVar8;
  *(undefined4 *)(param_1 + 0xf) = uVar9;
  *(undefined4 *)((longlong)param_1 + 0x7c) = uVar10;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  plVar18 = (longlong *)uStack_c0;
  if (uStack_c0 != (undefined **)0x0) {
    LOCK();
    plVar1 = (longlong *)(uStack_c0 + 1);
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*uStack_c0)(uStack_c0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  puVar11 = (undefined8 *)FUN_18011a7d8(0x80);
  puVar11[1] = 0x100000001;
  *puVar11 = std::_Ref_count_obj2<TekkenOverlayCommon::ImGuiLogger>::vftable;
  puVar11[2] = TekkenOverlayCommon::ImGuiLogger::vftable;
  puVar11[3] = 0;
  puVar11[4] = 0;
  puVar11[5] = 0;
  puVar11[6] = 0;
  puVar11[7] = 0;
  puVar11[8] = 0;
  puVar11[9] = 0;
  puVar11[10] = 0;
  puVar11[0xb] = 0;
  *(undefined4 *)(puVar11 + 0xc) = 0xffffffff;
  *(undefined4 *)(puVar11 + 3) = 2;
  *(undefined8 *)((longlong)puVar11 + 100) = 0;
  *(undefined8 *)((longlong)puVar11 + 0x6c) = 0;
  puVar11[0xe] = 0;
  puVar11[0xf] = 0;
  param_1[0x4a] = (undefined *)(puVar11 + 2);
  plVar18 = (longlong *)param_1[0x4b];
  param_1[0x4b] = (undefined *)puVar11;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_c8 = (undefined **)CONCAT71(local_c8._1_7_,1);
  uStack_c0 = (void *)0x0;
  local_b8 = 0;
  pcStack_b0 = (code *)0x0;
  local_a8 = (undefined **)0xf;
  local_a0 = (undefined **)0x0;
  plStack_98 = (longlong *)0x0;
  local_90 = (longlong *)0x0;
  FUN_18007fb30(local_178);
  local_68 = (undefined8 *)FUN_18011a7d8(0x90);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::SettingsManager>::vftable;
  pcVar15 = (char *)(local_68 + 2);
  FUN_1800461f0(pcVar15,(uint *)local_178);
  param_1[2] = pcVar15;
  plVar18 = (longlong *)param_1[3];
  param_1[3] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  if (7 < local_160) {
    pvVar14 = local_178[0];
    if ((0xfff < local_160 * 2 + 2) &&
       (pvVar14 = *(void **)((longlong)local_178[0] + -8),
       0x1f < (ulonglong)((longlong)local_178[0] + (-8 - (longlong)pvVar14)))) goto LAB_18003d43c;
    free(pvVar14);
  }
  plVar18 = plStack_98;
  if (plStack_98 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_98 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_98)(plStack_98);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  if ((undefined **)0xf < local_a8) {
    pvVar14 = uStack_c0;
    if ((0xfff < (longlong)local_a8 + 1U) &&
       (pvVar14 = *(void **)((longlong)uStack_c0 + -8),
       0x1f < (ulonglong)((longlong)uStack_c0 + (-8 - (longlong)pvVar14)))) goto LAB_18003d43c;
    free(pvVar14);
  }
  local_c8 = (undefined **)((ulonglong)local_c8 & 0xffffffffffffff00);
  ppuVar3 = param_1 + 8;
  local_68 = (undefined8 *)FUN_18011a7d8(0x168);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::DataAccess::TekkenGateway>::vftable;
  puVar11 = local_68 + 2;
  FUN_1800469f0(puVar11,(longlong *)ppuVar3,&DAT_180161000,&DAT_180161020,&DAT_180161040,
                &DAT_180161140,&DAT_1801611c0,(undefined1 *)&local_c8);
  param_1[6] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[7];
  param_1[7] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x68);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::DefaultFontChanger>::vftable;
  if (param_1[0xb] == (undefined *)0x0) {
    uStack_c0 = (undefined **)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0xb] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    uStack_c0 = (undefined **)param_1[0xb];
  }
  puVar11 = local_68 + 2;
  local_c8 = (undefined **)param_1[10];
  FUN_180019240(puVar11,&local_c8,ppuVar3);
  param_1[0x37] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x38];
  param_1[0x38] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003c17d:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_130 = (longlong *)param_1[0x38];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x38];
    if ((undefined8 *)param_1[0x38] != (undefined8 *)0x0) goto LAB_18003c17d;
    plStack_130 = (longlong *)0x0;
  }
  local_138 = param_1[0x37];
  FUN_1800471a0(pcVar15,(longlong)local_138);
  plVar18 = plStack_130;
  ppuVar4 = param_1 + 6;
  if (plStack_130 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_130 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_130)(plStack_130);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0xa0);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::DataAccess::FPSUnlockerGateway>::vftable;
  puVar11 = local_68 + 2;
  FUN_180047f50(puVar11,(longlong *)ppuVar4,(longlong *)ppuVar3,&DAT_1801610c0);
  param_1[0x13] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x14];
  param_1[0x14] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x28);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::FPSUnlocker>::vftable;
  if (param_1[0x14] == (undefined *)0x0) {
    uStack_c0 = (undefined **)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0x14] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    uStack_c0 = (undefined **)param_1[0x14];
  }
  puVar11 = local_68 + 2;
  local_c8 = (undefined **)param_1[0x13];
  FUN_18007a3a0((undefined1 *)puVar11,&local_c8);
  param_1[0x17] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x18];
  param_1[0x18] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003c312:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_120 = (longlong *)param_1[0x18];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x18];
    if ((undefined8 *)param_1[0x18] != (undefined8 *)0x0) goto LAB_18003c312;
    plStack_120 = (longlong *)0x0;
  }
  local_128 = param_1[0x17];
  FUN_180048100(pcVar15,local_128);
  plVar18 = plStack_120;
  if (plStack_120 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_120 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_120)(plStack_120);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x188);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::DataAccess::PerformanceStagesGateway>::vftable;
  ppppppcVar17 = (char ******)(local_68 + 2);
  FUN_180048780(ppppppcVar17,(char ******)&DAT_1801610e0,ppuVar4,ppuVar3,&DAT_180161240,
                &DAT_180161300,&DAT_1801611e0);
  param_1[0x19] = (undefined *)ppppppcVar17;
  plVar18 = (longlong *)param_1[0x1a];
  param_1[0x1a] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  FUN_18003df80(&local_c8,(longlong *)(param_1 + 0x19));
  uVar7 = (undefined4)local_c8;
  uVar8 = local_c8._4_4_;
  uVar9 = (undefined4)uStack_c0;
  uVar10 = uStack_c0._4_4_;
  local_c8 = (undefined **)0x0;
  uStack_c0 = (undefined **)0x0;
  plVar18 = (longlong *)param_1[0x1c];
  *(undefined4 *)(param_1 + 0x1b) = uVar7;
  *(undefined4 *)((longlong)param_1 + 0xdc) = uVar8;
  *(undefined4 *)(param_1 + 0x1c) = uVar9;
  *(undefined4 *)((longlong)param_1 + 0xe4) = uVar10;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  plVar18 = (longlong *)uStack_c0;
  if (uStack_c0 != (undefined **)0x0) {
    LOCK();
    plVar1 = (longlong *)(uStack_c0 + 1);
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*uStack_c0)(uStack_c0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  pcVar15 = param_1[2];
  if (param_1[0x1c] == (undefined *)0x0) {
    plVar18 = (longlong *)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0x1c] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    plVar18 = (longlong *)param_1[0x1c];
  }
  local_158 = param_1[0x1b];
  plStack_150 = plVar18;
  FUN_180048f10(pcVar15,(longlong)local_158);
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x130);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::EngineFlags>::vftable;
  plVar18 = local_68 + 2;
  puVar16 = &DAT_1801613c0;
  FUN_180049d80(plVar18,(longlong *)ppuVar3,&DAT_1801613c0);
  param_1[0x29] = (undefined *)plVar18;
  plVar18 = (longlong *)param_1[0x2a];
  param_1[0x2a] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003c583:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_110 = (longlong *)param_1[0x2a];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x2a];
    if ((undefined8 *)param_1[0x2a] != (undefined8 *)0x0) goto LAB_18003c583;
    plStack_110 = (longlong *)0x0;
  }
  local_118 = param_1[0x29];
  FUN_180049ed0(pcVar15,(longlong)local_118);
  plVar18 = plStack_110;
  if (plStack_110 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_110 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_110)(plStack_110);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x50);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::Credits>::vftable;
  plVar18 = local_68 + 2;
  FUN_180077940(plVar18);
  param_1[0x33] = (undefined *)plVar18;
  plVar18 = (longlong *)param_1[0x34];
  param_1[0x34] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x48);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::View::CreditsView>::vftable;
  puVar11 = local_68 + 2;
  FUN_180078b90((undefined1 *)puVar11,param_1 + 0x33,puVar16);
  param_1[0x35] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x36];
  param_1[0x36] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x48);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::DonationNotification>::vftable;
  puVar11 = local_68 + 2;
  FUN_180052950(puVar11,ppuVar4,param_1 + 2);
  param_1[0x39] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x3a];
  param_1[0x3a] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_c8 = std::
             _Func_impl_no_alloc<`public:_void___cdecl_Tekken8Overlay::Tekken8Overlay::FinishInitializingOverlay(void)___ptr64'::`1'::<lambda_3>,void>
             ::vftable;
  plVar18 = (longlong *)param_1[0x11];
  uStack_c0 = param_1;
  local_90 = &local_c8;
  if (plVar18 == (longlong *)param_1[0x12]) {
    FUN_180042d50((ulonglong *)(param_1 + 0x10),plVar18,&local_c8);
    if (local_90 != (longlong *)0x0) {
      (**(code **)(*local_90 + 0x20))(local_90,local_90 != &local_c8);
    }
  }
  else {
    plVar18[7] = 0;
    if (&local_c8 != (longlong *)0x0) {
      lVar12 = FUN_180053720((longlong)&local_c8,plVar18);
      plVar18[7] = lVar12;
      if (local_90 != (longlong *)0x0) {
        (**(code **)(*local_90 + 0x20))(local_90,local_90 != &local_c8);
      }
    }
    param_1[0x11] = param_1[0x11] + 0x40;
  }
  local_c8 = std::
             _Func_impl_no_alloc<`public:_void___cdecl_Tekken8Overlay::Tekken8Overlay::FinishInitializingOverlay(void)___ptr64'::`1'::<lambda_4>,void>
             ::vftable;
  plVar18 = (longlong *)param_1[0x11];
  if (plVar18 == (longlong *)param_1[0x12]) {
    uStack_c0 = param_1;
    local_90 = &local_c8;
    FUN_180042d50((ulonglong *)(param_1 + 0x10),plVar18,&local_c8);
    if (local_90 != (longlong *)0x0) {
      (**(code **)(*local_90 + 0x20))(local_90,local_90 != &local_c8);
    }
  }
  else {
    plVar18[7] = 0;
    uStack_c0 = param_1;
    local_90 = &local_c8;
    if (&local_c8 != (longlong *)0x0) {
      lVar12 = FUN_180054040((longlong)&local_c8,plVar18);
      plVar18[7] = lVar12;
      if (local_90 != (longlong *)0x0) {
        (**(code **)(*local_90 + 0x20))(local_90,local_90 != &local_c8);
      }
    }
    param_1[0x11] = param_1[0x11] + 0x40;
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x40);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::FOVChanger>::vftable;
  puVar11 = local_68 + 2;
  FUN_180054080(puVar11,ppuVar3,&DAT_1801613e0);
  param_1[0x44] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x45];
  param_1[0x45] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003c91c:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_100 = (longlong *)param_1[0x45];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x45];
    if ((undefined8 *)param_1[0x45] != (undefined8 *)0x0) goto LAB_18003c91c;
    plStack_100 = (longlong *)0x0;
  }
  local_108 = param_1[0x44];
  FUN_1800541d0(pcVar15,(longlong)local_108);
  plVar18 = plStack_100;
  if (plStack_100 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_100 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_100)(plStack_100);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x50);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::NetworkLag>::vftable;
  puVar11 = local_68 + 2;
  FUN_180054ff0(puVar11,&DAT_180161340);
  param_1[0x2d] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x2e];
  param_1[0x2e] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003ca07:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_f0 = (longlong *)param_1[0x2e];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x2e];
    if ((undefined8 *)param_1[0x2e] != (undefined8 *)0x0) goto LAB_18003ca07;
    plStack_f0 = (longlong *)0x0;
  }
  local_f8 = param_1[0x2d];
  FUN_180055c00(pcVar15,(longlong)local_f8);
  plVar18 = plStack_f0;
  if (plStack_f0 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_f0 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_f0)(plStack_f0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x40);
  local_68[1] = 0x100000001;
  *local_68 = std::
              _Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::AddConsoleModGateway<Tekken8Overlay::DataAccess::UnrealEngineGateway<void>_>_>
              ::vftable;
  if (param_1[9] == (undefined *)0x0) {
    uStack_c0 = (undefined **)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[9] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    uStack_c0 = (undefined **)param_1[9];
  }
  puVar11 = local_68 + 2;
  local_c8 = (undefined **)*ppuVar3;
  FUN_1800562b0(puVar11,&local_c8);
  param_1[0x1f] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x20];
  param_1[0x20] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x48);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::BusinessLayer::AddConsoleMod>::vftable;
  if (param_1[0x20] == (undefined *)0x0) {
    uStack_c0 = (undefined **)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0x20] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    uStack_c0 = (undefined **)param_1[0x20];
  }
  puVar11 = local_68 + 2;
  local_c8 = (undefined **)param_1[0x1f];
  FUN_180077360(puVar11,&local_c8,'\x01');
  param_1[0x1d] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x1e];
  param_1[0x1e] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
LAB_18003cbc1:
    LOCK();
    *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
    UNLOCK();
    plStack_e0 = (longlong *)param_1[0x1e];
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x1e];
    if ((undefined8 *)param_1[0x1e] != (undefined8 *)0x0) goto LAB_18003cbc1;
    plStack_e0 = (longlong *)0x0;
  }
  local_e8 = param_1[0x1d];
  FUN_180056900(pcVar15,(longlong)local_e8);
  plVar18 = plStack_e0;
  if (plStack_e0 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_e0 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_e0)(plStack_e0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x50);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::View::MiscMenuView>::vftable;
  plVar18 = local_68 + 2;
  FUN_180056e30(plVar18,(longlong *)(param_1 + 0x2d),(longlong *)(param_1 + 0x1d));
  param_1[0x2b] = (undefined *)plVar18;
  plVar18 = (longlong *)param_1[0x2c];
  param_1[0x2c] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  plVar18 = (longlong *)param_1[0xe];
  FUN_18007db00(&local_c8,&LAB_18001c050,FUN_18001c060,&PTR_LAB_180122f80);
  pcStack_b0 = FUN_18003e080;
  local_a8 = param_1;
  FUN_18007d0c0(*plVar18,(longlong)&local_c8,0,0);
  puVar16 = param_1[0xe];
  local_b8 = 0;
  pcStack_b0 = (code *)0x0;
  local_c8 = (undefined **)0x0;
  uStack_c0 = (void *)0x0;
  local_c8 = (undefined **)FUN_18011a7d8(0x20);
  local_b8 = 0x10;
  pcStack_b0 = (code *)0x1f;
  builtin_strncpy((char *)local_c8,"Display Settings",0x11);
  local_a8 = std::
             _Func_impl_no_alloc<`public:_void___cdecl_Tekken8Overlay::Tekken8Overlay::FinishInitializingOverlay(void)___ptr64'::`1'::<lambda_5>,void>
             ::vftable;
  puVar11 = *(undefined8 **)(puVar16 + 0x20);
  local_a0 = param_1;
  local_70 = &local_a8;
  if (puVar11 == *(undefined8 **)(puVar16 + 0x28)) {
    FUN_180043060((longlong *)(puVar16 + 0x18),(undefined4 *)puVar11,(undefined4 *)&local_c8);
  }
  else {
    puVar11[2] = 0;
    puVar11[3] = 0;
    *puVar11 = 0;
    puVar11[1] = 0;
    puVar11[2] = 0x10;
    puVar11[3] = 0x1f;
    *puVar11 = local_c8;
    puVar11[1] = uStack_c0;
    local_b8 = 0;
    pcStack_b0 = (code *)0xf;
    local_c8 = (undefined **)((ulonglong)local_c8 & 0xffffffffffffff00);
    puVar11[0xb] = 0;
    if (&local_a8 != (undefined ***)0x0) {
      uVar13 = FUN_180058120((longlong)&local_a8,puVar11 + 4);
      puVar11[0xb] = uVar13;
      if (local_70 != (undefined ***)0x0) {
        (*(code *)(*local_70)[4])(local_70,local_70 != &local_a8);
        local_70 = (undefined ***)0x0;
      }
    }
    *(longlong *)(puVar16 + 0x20) = *(longlong *)(puVar16 + 0x20) + 0x60;
  }
  if (local_70 != (undefined ***)0x0) {
    (*(code *)(*local_70)[4])(local_70,local_70 != &local_a8);
    local_70 = (undefined ***)0x0;
  }
  if (0xf < pcStack_b0) {
    pcVar15 = (char *)local_c8;
    if ((0xfff < (longlong)pcStack_b0 + 1U) &&
       (pcVar15 = *(char **)((longlong)local_c8 + -8),
       (char *)0x1f < (char *)((longlong)local_c8 + (-8 - (longlong)pcVar15)))) goto LAB_18003d43c;
    free(pcVar15);
  }
  puVar16 = param_1[0xe];
  uStack_c0 = (void *)0x0;
  local_b8 = 4;
  pcStack_b0 = (code *)0xf;
  local_c8 = (undefined **)0x6373694d;
  local_a8 = std::
             _Func_impl_no_alloc<`public:_void___cdecl_Tekken8Overlay::Tekken8Overlay::FinishInitializingOverlay(void)___ptr64'::`1'::<lambda_6>,void>
             ::vftable;
  puVar11 = *(undefined8 **)(puVar16 + 0x20);
  if (puVar11 == *(undefined8 **)(puVar16 + 0x28)) {
    local_a0 = param_1;
    local_70 = &local_a8;
    FUN_180043060((longlong *)(puVar16 + 0x18),(undefined4 *)puVar11,(undefined4 *)&local_c8);
  }
  else {
    puVar11[2] = 0;
    puVar11[3] = 0;
    *puVar11 = 0;
    puVar11[1] = 0;
    puVar11[2] = 4;
    puVar11[3] = 0xf;
    *puVar11 = 0x6373694d;
    puVar11[1] = 0;
    local_b8 = 0;
    pcStack_b0 = (code *)0xf;
    local_c8 = (undefined **)0x63736900;
    puVar11[0xb] = 0;
    local_a0 = param_1;
    local_70 = &local_a8;
    if (&local_a8 != (undefined ***)0x0) {
      uVar13 = FUN_180058160((longlong)&local_a8,puVar11 + 4);
      puVar11[0xb] = uVar13;
      if (local_70 != (undefined ***)0x0) {
        (*(code *)(*local_70)[4])(local_70,local_70 != &local_a8);
        local_70 = (undefined ***)0x0;
      }
    }
    *(longlong *)(puVar16 + 0x20) = *(longlong *)(puVar16 + 0x20) + 0x60;
  }
  if (local_70 != (undefined ***)0x0) {
    (*(code *)(*local_70)[4])(local_70,local_70 != &local_a8);
    local_70 = (undefined ***)0x0;
  }
  if (0xf < pcStack_b0) {
    pcVar15 = (char *)local_c8;
    if ((0xfff < (longlong)pcStack_b0 + 1U) &&
       (pcVar15 = *(char **)((longlong)local_c8 + -8),
       (char *)0x1f < (char *)((longlong)local_c8 + (-8 - (longlong)pcVar15)))) {
LAB_18003d43c:
                    /* WARNING: Does not return */
      pcVar6 = (code *)invalidInstructionException();
      (*pcVar6)();
    }
    free(pcVar15);
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x3c0);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::Interpolation>::vftable;
  puVar11 = local_68 + 2;
  FUN_180058d00(puVar11,ppuVar4,(longlong *)ppuVar3,&DAT_180161280,&DAT_1801612a0,&DAT_1801612c0,
                param_1 + 0x4a);
  ppuVar5 = param_1 + 0x25;
  param_1[0x25] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x26];
  param_1[0x26] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  FUN_18003e630(&local_c8,(longlong *)ppuVar5);
  uVar7 = (undefined4)local_c8;
  uVar8 = local_c8._4_4_;
  uVar9 = (undefined4)uStack_c0;
  uVar10 = uStack_c0._4_4_;
  local_c8 = (undefined **)0x0;
  uStack_c0 = (undefined **)0x0;
  plVar18 = (longlong *)param_1[0x28];
  *(undefined4 *)(param_1 + 0x27) = uVar7;
  *(undefined4 *)((longlong)param_1 + 0x13c) = uVar8;
  *(undefined4 *)(param_1 + 0x28) = uVar9;
  *(undefined4 *)((longlong)param_1 + 0x144) = uVar10;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  plVar18 = (longlong *)uStack_c0;
  if (uStack_c0 != (undefined **)0x0) {
    LOCK();
    plVar1 = (longlong *)(uStack_c0 + 1);
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*uStack_c0)(uStack_c0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  pcVar15 = param_1[2];
  if (param_1[0x26] == (undefined *)0x0) {
    plVar18 = (longlong *)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0x26] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    plVar18 = (longlong *)param_1[0x26];
  }
  local_148 = *ppuVar5;
  plStack_140 = plVar18;
  FUN_180059110(pcVar15,(longlong)local_148);
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x1d8);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::BusinessLayer::DisplaySettings>::vftable;
  puVar11 = local_68 + 2;
  FUN_1800198b0(puVar11,ppuVar4,ppuVar3,param_1 + 0x35);
  param_1[0x21] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0x22];
  param_1[0x22] = (undefined *)local_68;
  if (plVar18 == (longlong *)0x0) {
    pcVar15 = param_1[2];
    puVar11 = local_68;
  }
  else {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
    pcVar15 = param_1[2];
    puVar11 = (undefined8 *)param_1[0x22];
    if ((undefined8 *)param_1[0x22] == (undefined8 *)0x0) {
      plStack_d0 = (longlong *)0x0;
      goto LAB_18003d16f;
    }
  }
  LOCK();
  *(int *)(puVar11 + 1) = *(int *)(puVar11 + 1) + 1;
  UNLOCK();
  plStack_d0 = (longlong *)param_1[0x22];
LAB_18003d16f:
  local_d8 = (undefined4 *)param_1[0x21];
  FUN_180059920(pcVar15,local_d8);
  plVar18 = plStack_d0;
  if (plStack_d0 != (longlong *)0x0) {
    LOCK();
    plVar1 = plStack_d0 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plStack_d0)(plStack_d0);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  local_68 = (undefined8 *)FUN_18011a7d8(0x360);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<Tekken8Overlay::View::DisplaySettingsView>::vftable;
  plVar18 = local_68 + 2;
  FUN_180069270(plVar18,(longlong *)(param_1 + 0x21),(ulonglong *)(param_1 + 0x17),
                (longlong *)(param_1 + 0x1b),(longlong *)ppuVar5,(longlong *)(param_1 + 0x37),
                (longlong *)(param_1 + 0x29),(longlong *)(param_1 + 0x44));
  param_1[0x23] = (undefined *)plVar18;
  plVar18 = (longlong *)param_1[0x24];
  param_1[0x24] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  puVar16 = param_1[10];
  local_68 = (undefined8 *)FUN_18011a7d8(0x48);
  local_68[1] = 0x100000001;
  *local_68 = std::_Ref_count_obj2<TekkenOverlayCommon::DataAccess::WindowProcedureHandler>::vftable
  ;
  if (param_1[0xf] == (undefined *)0x0) {
    uStack_c0 = (undefined **)0x0;
  }
  else {
    LOCK();
    piVar2 = (int *)(param_1[0xf] + 8);
    *piVar2 = *piVar2 + 1;
    UNLOCK();
    uStack_c0 = (undefined **)param_1[0xf];
  }
  puVar11 = local_68 + 2;
  local_c8 = (undefined **)param_1[0xe];
  FUN_18007bf00(puVar11,*(undefined8 *)(puVar16 + 0x68),&local_c8);
  param_1[0xc] = (undefined *)puVar11;
  plVar18 = (longlong *)param_1[0xd];
  param_1[0xd] = (undefined *)local_68;
  if (plVar18 != (longlong *)0x0) {
    LOCK();
    plVar1 = plVar18 + 1;
    *(int *)plVar1 = (int)*plVar1 + -1;
    UNLOCK();
    if ((int)*plVar1 == 0) {
      (**(code **)*plVar18)(plVar18);
      LOCK();
      piVar2 = (int *)((longlong)plVar18 + 0xc);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      if (*piVar2 == 0) {
        (**(code **)(*plVar18 + 8))(plVar18);
      }
    }
  }
  plVar18 = (longlong *)param_1[0xc];
  FUN_18007db00(&local_c8,FUN_18005ca80,FUN_18005cac0,&PTR_LAB_1801232d0);
  pcStack_b0 = FUN_18003e730;
  local_a8 = param_1;
  FUN_18007d0c0(*plVar18,(longlong)&local_c8,0,0);
  FUN_18007c0b0((longlong)param_1[0xc]);
  puVar16 = param_1[10];
  FUN_18007db00(&local_c8,&LAB_1800195c0,FUN_1800195e0,&PTR_LAB_180121d40);
  pcStack_b0 = FUN_18003e7e0;
  local_a8 = param_1;
  FUN_18007d0c0(*(longlong *)(puVar16 + 8),(longlong)&local_c8,0,0);
  return;
}


